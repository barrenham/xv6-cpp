module;
#include "kernel/services/scheduler/shared/task.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>
#include "tests/process_storage_test_hooks.h"

module xv.process;
import :manager.records;
import :manager;
import :manager.storage;
import :arch;
import :arch.internal.cpu;
import :manager.storage.paged;
import xv.scheduler;
import :manager.wait;
import :poll_wait;

namespace xv::process::test
{
template <typename Queue>
class ProcessQueue
{
public:
  ProcessQueue() = default;
  explicit ProcessQueue(xv::scheduling::Kind kind) : queue_(kind) {}

  void initialize() { queue_.initialize(); }
  bool change_policy(xv::scheduling::Kind kind) { return queue_.change_policy(kind); }
  xv::scheduling::Kind policy_kind() const { return queue_.policy_kind(); }
  void policy_snapshot(unsigned &kind, unsigned long &changes,
                       unsigned long &waiting, unsigned long &running)
  {
    queue_.policy_snapshot(kind, changes, waiting, running);
  }


  void enqueue(Process &process) { queue_.enqueue(*process.scheduling_task()); }
  void start(Process &process) { queue_.start(*process.scheduling_task()); }
  void stop(Process &process) { queue_.stop(*process.scheduling_task()); }
  bool tick(Process &process) { return queue_.tick(*process.scheduling_task(), 1); }

  Process *take(int hart)
  {
    auto *task = queue_.take(hart);
    return task ? static_cast<Process *>(task->execution.token) : nullptr;
  }

private:
  Queue queue_;
};

using FifoReadyQueue = ProcessQueue<xv::scheduler::FifoReadyQueue>;
using PolicyReadyQueue = ProcessQueue<xv::scheduler::PolicyReadyQueue>;

// Backend lock primitives are protected so alternative storage implementations
// can use the exact same process lifetime protocol without exposing Process data.
class Access : public ProcessStore
{
public:

  using ProcessStore::lock;
  using ProcessStore::registered;
  using ProcessStore::unlock;
};

void check(bool condition, const char *message)
{
  if (!condition)
  {
    std::fprintf(stderr, "FAIL: %s\n", message);
    std::exit(1);
  }
}

class ByAddress final : public ProcessPredicate
{
public:

  explicit ByAddress(Process *expected) : expected_(expected)
  {
  }

  bool matches(Process &process) override
  {
    return &process == expected_;
  }

private:

  Process *expected_;
};

class Count final : public ProcessVisitor
{
public:

  void visit(Process &process) override
  {
    check(process.kernel_stack() != 0, "published descriptor has a stack");
    ++count;
  }

  unsigned count = 0;
};

void policy_queues()
{
  for (auto kind : {xv::scheduling::Kind::Cfs, xv::scheduling::Kind::Feedback, xv::scheduling::Kind::RoundRobin})
  {
    PagedProcessStore store;
    PolicyReadyQueue ready(kind);
    store.initialize();
    ready.initialize();
    auto *pinned = store.allocate();
    Access::unlock(*pinned);
    check(pinned->pin_cpu(0) == 0, "policy affinity fixture");
    Access::lock(*pinned);
    ready.enqueue(*pinned);
    Access::unlock(*pinned);
    auto *unbound = store.allocate();
    ready.enqueue(*unbound);
    Access::unlock(*unbound);
    check(ready.take(1) == unbound,
          "policy queue skips pinned work without taking process lock");
    Access::lock(*unbound);
    ready.start(*unbound);
    check(ready.tick(*unbound) == (kind == xv::scheduling::Kind::RoundRobin),
          "fresh dispatch uses policy preemption contract");
    for (auto desired : {xv::scheduling::Kind::Feedback, xv::scheduling::Kind::RoundRobin,
                         xv::scheduling::Kind::Cfs})
    {
      check(ready.change_policy(desired) && ready.policy_kind() == desired,
            "live adapter policy change");
      unsigned policy;
      unsigned long changes, waiting, running;
      ready.policy_snapshot(policy, changes, waiting, running);
      check(policy == static_cast<unsigned>(desired) && waiting == 1 && running == 1,
            "live adapter conserves running and affinity-pinned work");
    }
    ready.stop(*unbound);
    store.release(unbound);
    check(ready.take(0) == pinned,
          "policy queue leaves pinned entity available");
    Access::lock(*pinned);
    ready.start(*pinned);
    ready.stop(*pinned);
    store.release(pinned);
    check(!ready.take(0) && store.count() == 0 && xv_storage_live_pages() == 0,
          "policy queue preserves descriptor ownership and complete reclamation");
  }
}

void task_tokens()
{
  PagedProcessStore store;
  store.initialize();
  auto *task = store.allocate(41);
  check(task, "allocate token owner");
  const auto old = task->task_token();
  const auto execution = ExecutionStateManager::token(*task);
  check(ExecutionStateManager::borrow(*task, execution) != nullptr, "borrow live execution record");
  store.release(task);

  task = store.allocate(41);
  check(task && task->task_token() != old, "PID reuse issues a new token");
  check(!ExecutionStateManager::borrow(*task, execution), "stale execution token rejected");
  const auto current = task->task_token();
  Access::unlock(*task);
  check(!store.find_token(old), "stale process token rejected after PID reuse");
  auto *found = store.find_token(current);
  check(found == task, "current token returns a locked descriptor");
  store.release(found);

  auto *kernel = store.allocate_kernel_execution(-41);
  check(kernel, "allocate kernel token owner");
  const auto kernel_token = kernel->task_token();
  Access::unlock(*kernel);
  auto *kernel_found = store.find_token(kernel_token);
  check(kernel_found == kernel, "kernel token returns a locked descriptor");
  store.release(kernel_found);
  check(!store.find_token(kernel_token), "retired kernel token has no owner");
  check(!store.count() && xv_storage_live_pages() == 0, "token retirement frees backing storage");
}

void pid_index()
{
  PagedProcessStore store;
  store.initialize();
  std::vector<Process *> processes;
  for (int pid = 1; pid <= 256; ++pid)
  {
    auto *process = store.allocate(pid);
    check(process && process->id() == pid, "PID set before registry publication");
    processes.push_back(process);
    Access::unlock(*process);
  }
  check(!store.find_pid(0) && !store.find_pid(-1) && !store.find_pid(257),
        "missing PID lookup");
  const auto pages = xv_storage_live_pages();
  check(!store.allocate(128) && !store.allocate(-1) && store.count() == 256 &&
            xv_storage_live_pages() == pages,
        "duplicate and invalid PID roll back descriptor and stack");
  // Reverse lookups plus alternating deletion exercise both tree and registry links.
  for (int pid = 256; pid; --pid)
  {
    auto *process = store.find_pid(pid);
    check(process == processes[pid - 1],
          "indexed PID lookup returns locked stable descriptor");
    Access::unlock(*process);
  }
  for (unsigned parity = 0; parity < 2; ++parity)
  {
    for (unsigned i = parity; i < processes.size(); i += 2)
    {
      auto *process = store.find_pid(int(i + 1));
      check(process == processes[i], "PID survives unrelated rotations and removals");
      store.release(process);
      check(!store.find_pid(int(i + 1)), "retired PID absent before storage reuse");
    }
  }
  check(!store.count() && !xv_storage_live_pages(), "PID tree fully reclaimed");
  std::atomic<bool> stop{false};
  std::thread observer(
      [&]
      {
        while (!stop.load())
        {
          for (int pid = 1; pid <= 4; ++pid)
          {
            if (auto *process = store.find_pid(pid))
            {
              check(process->id() == pid, "concurrent indexed lookup pins identity");
              Access::unlock(*process);
            }
          }
        }
      });
  std::vector<std::thread> writers;
  for (int pid = 1; pid <= 4; ++pid)
  {
    writers.emplace_back(
        [&, pid]
        {
          for (unsigned i = 0; i < 200; ++i)
          {
            auto *process = store.allocate(pid);
            check(process != nullptr, "PID can be reused only after retirement");
            Access::unlock(*process);
            process = store.find_pid(pid);
            check(process != nullptr, "writer finds its PID");
            store.release(process);
          }
        });
  }
  for (auto &writer : writers)
  {
    writer.join();
  }
  stop.store(true);
  observer.join();
  check(!store.count() && !xv_storage_live_pages(),
        "concurrent PID lookup/reuse/removal has no leaks");
}

void kernel_execution()
{
  PagedProcessStore store;
  store.initialize();
  auto *task = store.allocate_kernel_execution(-1);
  check(task && task->id() == 0 && task->thread_id() == -1 && task->kernel_stack() &&
            task->scheduling_task() && !internal::user_address_space(*task),
        "kernel execution has a scheduler identity and no user process resources");
  Access::unlock(*task);
  Count count;
  ByAddress by_address(task);
  store.visit(count);
  check(!store.count() && !count.count && !store.find(by_address) && !store.find_pid(-1),
        "kernel execution is absent from the process registry");
  Access::lock(*task);
  store.release(task);
  check(!xv_storage_live_pages(), "unregistered execution can release its storage");
}

void basic()
{
  PagedProcessStore store;
  FifoReadyQueue ready;
  store.initialize();
  ready.initialize();
  std::vector<Process *> processes;
  for (int i = 0; i < 192; ++i)
  {
    auto *process = store.allocate();
    check(process, "registry grows beyond 64 descriptors");
    processes.push_back(process);
    ready.enqueue(*process);
    Access::unlock(*process);
  }
  check(store.count() == processes.size(), "dynamic live descriptor count");
  Count count;
  store.visit(count);
  check(count.count == processes.size(), "visitor covers the dynamic registry");
  for (auto *process : processes)
  {
    ByAddress key(process);
    auto *found = store.find(key);
    check(found == process, "addresses remain stable across growth");
    Access::unlock(*found);
    check(ready.take(0) == process,
          "FIFO order independent of registry order");
  }
  check(ready.take(0) == nullptr, "empty queue");
  for (auto *process : processes)
  {
    Access::lock(*process);
    store.release(process);
  }
  check(store.count() == 0 && xv_storage_live_pages() == 0,
        "descriptors and stacks are fully reclaimed");

  for (int budget = 0; budget <= 2; ++budget)
  {
    xv_storage_fail_after(budget);
    check(!store.allocate(), "descriptor, stack, or scheduler task allocation failure is recoverable");
    check(store.count() == 0 && xv_storage_live_pages() == 0,
          "failed growth leaves no partial node or leaked stack");
  }
  xv_storage_fail_after(-1);
  auto *process = store.allocate();
  check(process != nullptr, "growth recovers after allocation failure");
  store.release(process);
}

void affinity()
{
  PagedProcessStore store;
  FifoReadyQueue ready;
  store.initialize();
  ready.initialize();
  auto *first = store.allocate();
  Access::unlock(*first);
  check(first->pin_cpu(-1) == -1 && first->pin_cpu(0) == 0, "affinity validation");
  Access::lock(*first);
  ready.enqueue(*first);
  Access::unlock(*first);
  auto *second = store.allocate();
  ready.enqueue(*second);
  Access::unlock(*second);
  check(ready.take(1) == second,
        "ineligible head does not block another hart");
  check(ready.take(1) == nullptr, "pinned process stays queued");
  check(ready.take(0) == first, "eligible hart claims pinned process");
  Access::lock(*first);
  store.release(first);
  Access::lock(*second);
  store.release(second);
}

void duplicate()
{
  auto child = fork();
  check(child >= 0, "fork native invariant check");
  if (child == 0)
  {
    PagedProcessStore store;
    FifoReadyQueue ready;
    store.initialize();
    ready.initialize();
    auto *process = store.allocate();
    ready.enqueue(*process);
    ready.enqueue(*process);
    std::_Exit(0);
  }
  int status = 0;
  check(waitpid(child, &status, 0) == child && WIFEXITED(status) &&
            WEXITSTATUS(status) == 99,
        "duplicate queue publication rejected");
}

void foreign_release()
{
  auto child = fork();
  check(child >= 0, "fork foreign registry invariant check");
  if (!child)
  {
    PagedProcessStore first, second;
    first.initialize();
    second.initialize();
    auto *one = first.allocate(1);
    Access::unlock(*one);
    auto *two = first.allocate(2);
    // The older node has a previous link: reject before touching either tree,
    // list or retirement state, rather than trusting those links as ownership.
    Access::unlock(*two);
    Access::lock(*one);
    second.release(one);
    std::_Exit(0);
  }
  int status = 0;
  check(waitpid(child, &status, 0) == child && WIFEXITED(status) &&
            WEXITSTATUS(status) == 99,
        "cross-registry release rejected before mutation");
}

class UnusedScheduler final : public Scheduler
{
public:

  const char *name() const override
  {
    return "unused native scheduler";
  }

  [[noreturn]] void run() override
  {
    std::_Exit(98);
  }

  void suspend() override
  {
    std::_Exit(98);
  }

  void yield() override
  {
    std::_Exit(98);
  }

  void make_runnable(Process &) override
  {
    std::_Exit(98);
  }
};

void channels()
{
  PagedProcessStore store;
  store.initialize();
  UnusedScheduler scheduler;
  WaitChannels waits(scheduler);
  waits.initialize();
  int first, second;
  for (int i = 0; i < 500; ++i)
  {
    auto *process = store.allocate();
    Access::unlock(*process);
    waits.prepare(*process, &first);
    waits.wake(&second); // an unrelated channel cannot remove this membership
    check(Access::registered(*process), "unrelated event preserves registration");
    waits.prepare(*process, &second); // replaces and unlinks the previous wait
    waits.wake(&first);
    check(Access::registered(*process), "replaced channel ignores stale event");
    if (i % 2)
    {
      waits.cancel(*process);
    }
    else
    {
      waits.wake(&second); // notify before a process actually sleeps
    }
    Access::lock(*process);
    store.release(process); // rejects dangling memberships
  }
  check(xv_storage_live_pages() == 0,
        "channel replacement/early wake/cancel reclaim safely");
}

void interrupted_channels()
{
  PagedProcessStore store;
  store.initialize();
  UnusedScheduler scheduler;
  WaitChannels waits(scheduler);
  waits.initialize();
  int event;
  auto *process = store.allocate();
  Access::unlock(*process);
  process->request_kill();
  waits.prepare(*process, &event, true);
  check(!Access::registered(*process),
        "fatal notification before prepare cannot sleep");
  check(process->is_killed() && process->termination_status() == -1,
        "legacy termination predicate preserved");
  waits.prepare(*process, &event);
  check(Access::registered(*process), "internal waits remain uninterruptible");
  waits.cancel(*process);
  Access::lock(*process);
  store.release(process);
  check(xv_storage_live_pages() == 0, "interrupted waits release all pages");
}

void concurrent_channels()
{
  PagedProcessStore store;
  store.initialize();
  UnusedScheduler scheduler;
  WaitChannels waits(scheduler);
  waits.initialize();
  int event;
  std::atomic<bool> stop{false};
  std::thread notifier(
      [&]
      {
        while (!stop.load())
        {
          waits.wake(&event);
          std::this_thread::yield();
        }
      });
  std::vector<std::thread> owners;
  for (int i = 0; i < 4; ++i)
  {
    owners.emplace_back(
        [&]
        {
          for (int n = 0; n < 200; ++n)
          {
            auto *process = store.allocate();
            Access::unlock(*process);
            waits.prepare(*process, &event);
            waits.cancel(*process);
            check(!Access::registered(*process), "cancel completes before reclamation");
            Access::lock(*process);
            store.release(process);
          }
        });
  }
  for (auto &owner : owners)
  {
    owner.join();
  }
  stop.store(true);
  notifier.join();
  check(store.count() == 0 && xv_storage_live_pages() == 0,
        "concurrent notifications cannot retain or dereference retired waiters");
}

void poll_subscriptions()
{
  PagedProcessStore store;
  store.initialize();
  UnusedScheduler scheduler;
  WaitChannels waits(scheduler);
  waits.initialize();
  auto *first = store.allocate();
  Access::unlock(*first);
  auto *second = store.allocate();
  Access::unlock(*second);
  int a, b, unrelated;
  const auto baseline = xv_storage_live_pages();
  {
    PollWait left(*first, waits), right(*second, waits);
    left.watch(&a);
    left.watch(&b);
    left.watch(&a);
    right.watch(&b);
    check(xv_storage_live_pages() == baseline,
          "small polls deduplicate subscriptions without allocating pages");
    waits.wake(&unrelated);
    waits.expire_timers(~0UL);
    check(!left.triggered() && !right.triggered(),
          "unrelated queues and ticks do not notify infinite poll");
    waits.wake(&a);
    check(left.triggered() && !right.triggered(), "only subscribed poll is notified");
    left.sleep(); // Notification before sleep must skip the scheduler.
    check(!left.triggered(), "early notification consumed without sleeping");
    waits.wake(&b);
    check(left.triggered() && right.triggered(), "shared queue notifies both contexts");
    left.sleep();
    right.sleep();
    left.set_deadline(500);
    left.set_deadline(1000);
    waits.expire_timers(500);
    check(!left.triggered(), "reset removes obsolete earlier deadline");
    left.cancel_deadline();
    waits.expire_timers(1000);
    check(!left.triggered(), "explicit cancel removes timer without notification");
    left.set_deadline(1000);
    waits.expire_timers(999);
    check(!left.triggered(), "timer does not notify before deadline");
    waits.expire_timers(1000);
    check(left.triggered() && !right.triggered(), "only due finite poll is notified");
    left.sleep();
    waits.expire_timers(1001);
    check(!left.triggered(), "deadline is removed after notification");
  }
  check(xv_storage_live_pages() == baseline, "poll destruction frees all pages");
  waits.wake(&a);
  waits.wake(&b);
  waits.expire_timers(~0UL);
  {
    PollWait observer(*first, waits), other(*second, waits);
    observer.watch(&a);
    other.watch(&a);
    waits.prepare(*first, &a);
    waits.prepare(*second, &a);
    waits.wake(&a, true);
    check(!Access::registered(*first) && Access::registered(*second),
          "single-process wake selects the oldest matching waiter");
    check(observer.triggered() && other.triggered(),
          "single-process wake still notifies all poll observers");
    waits.wake(&a, true);
    check(!Access::registered(*second), "next wake releases the remaining waiter");
  }
  {
    int channels[400];
    PollWait many(*first, waits);
    for (auto &channel : channels)
    {
      many.watch(&channel);
    }
    check(!many.failed() && xv_storage_live_pages() > baseline + 1,
          "hundreds of subscriptions span multiple owned pages");
    const auto allocated = xv_storage_live_pages();
    for (auto &channel : channels)
    {
      many.watch(&channel);
    }
    check(xv_storage_live_pages() == allocated,
          "duplicates on older pages do not allocate or subscribe twice");
    waits.wake(&channels[399]);
    check(many.triggered(), "subscription on a later page receives notification");
  }
  check(xv_storage_live_pages() == baseline,
        "multi-page destruction unsubscribes and frees every page");
  {
    PollWait early(*first, waits), middle(*first, waits), late(*first, waits);
    early.set_deadline(100);
    middle.set_deadline(200);
    late.set_deadline(300);
    waits.expire_timers(199);
    check(early.triggered() && !middle.triggered() && !late.triggered(),
          "expiry skips later deadlines to unlink a due tail");
    waits.expire_timers(200);
    check(middle.triggered() && !late.triggered(),
          "expiry unlinks a due interior entry while preserving the head");
    waits.expire_timers(300);
    check(late.triggered(), "last deadline remains linked until due");
  }
  xv_storage_fail_after(0);
  {
    auto *reserved = PollWait::open(*first, waits);
    check(reserved && xv_storage_live_pages() == baseline, "first routed poll uses reserved storage");
    check(!PollWait::open(*first, waits), "nested routed poll reports exhausted storage");
    PollWait::close(*reserved);

    auto *handle = PollWait::open(*first, waits);
    check(handle == reserved, "closing a routed poll makes its reservation reusable");
    auto &failed = *handle;
    failed.watch(&a);
    failed.watch(&b);
    check(!failed.failed() && xv_storage_live_pages() == baseline,
          "small polls and RPC waits survive zero allocation budget");
    int pool_channels[6];
    for (auto &channel : pool_channels)
    {
      failed.watch(&channel);
    }
    check(!failed.failed() && xv_storage_live_pages() == baseline,
          "eight service queues register with zero free pages");
    failed.set_deadline(1000);
    waits.wake(&a);
    check(failed.triggered(), "OOM subscription still receives a wakeup");
    failed.sleep();
    waits.expire_timers(1000);
    check(failed.triggered(), "OOM subscription still receives its deadline");
    int extra[PollWait::InlineSubscriptions];
    for (auto &channel : extra) failed.watch(&channel);
    check(failed.failed(), "large poll expansion failure is reported");
    PollWait::close(failed);
  }
  xv_storage_fail_after(-1);
  {
    auto *first_wait = PollWait::open(*first, waits);
    auto *nested = PollWait::open(*first, waits);
    check(first_wait && nested && xv_storage_live_pages() == baseline + 1,
          "nested routed polls obtain independent storage");
    PollWait::close(*nested);
    PollWait::close(*first_wait);
    check(xv_storage_live_pages() == baseline, "nested waits reclaim their backing pages");
  }
  std::atomic<bool> stop{false};
  std::thread notifier(
      [&]
      {
        while (!stop.load())
        {
          waits.wake(&a);
          waits.expire_timers(1000);
        }
      });
  for (int i = 0; i < 500; ++i)
  {
    PollWait wait(*first, waits);
    wait.watch(&a);
    wait.watch(&b);
    wait.set_deadline(1000);
  }
  stop.store(true);
  notifier.join();
  check(xv_storage_live_pages() == baseline,
        "concurrent notify/timer/destruction leave no dangling subscriptions");
  first->request_kill();
  {
    PollWait interrupted(*first, waits);
    interrupted.sleep(); // A pending signal skips sleep without recursive locking.
  }
  Access::lock(*first);
  store.release(first);
  Access::lock(*second);
  store.release(second);
  check(xv_storage_live_pages() == 0, "poll owners retire without residual waits");
}

void concurrent()
{
  PagedProcessStore store;
  FifoReadyQueue ready;
  store.initialize();
  ready.initialize();
  constexpr int Producers = 4, PerProducer = 200, Total = Producers * PerProducer;
  std::atomic<int> consumed{0};
  std::atomic<bool> stop{false};
  std::thread observer(
      [&]
      {
        while (!stop.load())
        {
          Count count;
          store.visit(count);
          std::this_thread::yield();
        }
      });
  std::vector<std::thread> workers;
  for (int i = 0; i < Producers; ++i)
  {
    workers.emplace_back(
        [&]
        {
          for (int n = 0; n < PerProducer; ++n)
          {
            auto *process = store.allocate();
            check(process != nullptr, "concurrent growth");
            ready.enqueue(*process);
            Access::unlock(*process);
          }
        });
  }
  for (int i = 0; i < 2; ++i)
  {
    workers.emplace_back(
        [&, i]
        {
          while (consumed.load() < Total)
          {
            if (auto *process = ready.take(i))
            {
              Access::lock(*process);
              store.release(process);
              ++consumed;
            }
            else
            {
              std::this_thread::yield();
            }
          }
        });
  }
  for (auto &worker : workers)
  {
    worker.join();
  }
  stop.store(true);
  observer.join();
  check(consumed == Total && store.count() == 0 && xv_storage_live_pages() == 0,
        "concurrent traversal/queue claims/removal preserve ownership");
}
} // namespace xv::process::test

extern "C" int run_process_storage_contracts()
{
  xv::process::test::policy_queues();
  xv::process::test::basic();
  xv::process::test::pid_index();
  xv::process::test::task_tokens();
  xv::process::test::kernel_execution();
  xv::process::test::foreign_release();
  xv::process::test::affinity();
  xv::process::test::duplicate();
  xv::process::test::channels();
  xv::process::test::interrupted_channels();
  xv::process::test::concurrent_channels();
  xv::process::test::poll_subscriptions();
  xv::process::test::concurrent();
  std::puts("process storage and ready queue contracts: passed");
  return 0;
}
