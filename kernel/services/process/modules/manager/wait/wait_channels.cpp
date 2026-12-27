module;
#include "kernel/routing/boundary/contracts/bound_request.h"
#include "kernel/core/support/flow.h"

module xv.process:manager.wait.wait_channels;
import :manager.records;
import :manager;
import :signals;
import :manager.wait.records;
import :lifecycle;
import :manager.wait;
import :manager.storage.platform;
import :poll_wait;

namespace xv::process
{
// A notification before this point clears chan, so the wait observes it.
void WaitChannels::sleep(Process &process)
{
  process.lock.acquire();
  if (WaitStateManager::of(process).chan)
  {
    process.state = ProcessState::Sleeping;
    scheduler_.suspend.send();
  }
  process.lock.release();
}


namespace flow = xv::flow;

struct WaitChannels::CancelFlow
{
  struct Context
  {
    WaitChannels &owner;
    Process &process;
    void *key;
    bool done = false;
  };

  static void attempt(Context &c) noexcept
  {
    auto &bucket = c.owner.buckets_[index(c.key)];
    xv::sync::ScopedLock bucket_guard(bucket.lock);
    xv::sync::ScopedLock process_guard(c.process.lock);
    c.done = __atomic_load_n(&WaitStateManager::of(c.process).wait_key_, __ATOMIC_RELAXED) == c.key;
    if (c.done)
    {
      unlink(bucket, c.process);
    }
  }

  static bool done(Context &c) noexcept
  {
    return c.done;
  }

  static void reload(Context &c) noexcept
  {
    c.key = __atomic_load_n(&WaitStateManager::of(c.process).wait_key_, __ATOMIC_ACQUIRE);
  }

  static bool registered(Context &c) noexcept
  {
    return c.key != nullptr;
  }
  struct Attempt;
  struct Reload;
  using Graph =
      flow::graph<Attempt,
                  flow::types<flow::node<Attempt, flow::action<&attempt>,
                                         flow::branch<flow::condition<&done>,
                                                      flow::stop, flow::go<Reload>>>,
                              flow::node<Reload, flow::action<&reload>,
                                         flow::branch<flow::condition<&registered>,
                                                      flow::go<Attempt>, flow::stop>>>>;
};

struct WaitChannels::PrepareFlow
{
  struct Context
  {
    Process &process;
    Bucket &bucket;
    void *channel;
    bool interruptible;
  };

  static bool interrupted(Context &c) noexcept
  {
    return c.interruptible && (SignalStateManager::of(c.process).killed || c.process.exec_stopped() ||
                               c.process.group_exit_requested() ||
                               SignalStateManager::of(c.process).pending_signals_.interrupting());
  }

  static void reject(Context &c) noexcept
  {
    if (SignalStateManager::of(c.process).pending_signals_.caught_signal())
    {
      SignalStateManager::of(c.process).syscall_interrupted_ = true;
    }
    WaitStateManager::of(c.process).chan = nullptr;
    WaitStateManager::of(c.process).interruptible_ = false;
  }

  static void publish(Context &c) noexcept
  {
    WaitStateManager::of(c.process).interruptible_ = c.interruptible;
    WaitStateManager::of(c.process).chan = c.channel;
    WaitStateManager::of(c.process).wait_next_ = c.bucket.head;
    c.bucket.head = &c.process;
    __atomic_store_n(&WaitStateManager::of(c.process).wait_key_, c.channel, __ATOMIC_RELEASE);
  }
  struct Check;
  struct Reject;
  struct Publish;
  using Graph = flow::graph<
      Check, flow::types<flow::node<Check, flow::noop,
                                    flow::branch<flow::condition<&interrupted>,
                                                 flow::go<Reject>, flow::go<Publish>>>,
                         flow::node<Reject, flow::action<&reject>, flow::stop>,
                         flow::node<Publish, flow::action<&publish>, flow::stop>>>;
};

struct WaitChannels::WakeFlow
{
  struct Context
  {
    WaitChannels &owner;
    Bucket &bucket;
    void *channel;
    Process *process, *next = nullptr;
    bool one_process = false;
  };

  static void scan(Context &c) noexcept
  {
    if (c.one_process)
    {
      // prepare() inserts at the head. Select the oldest matching waiter so
      // newly arriving RPC clients cannot continually bypass an older one.
      Process *oldest = nullptr;
      for (auto *candidate = c.process; candidate; candidate = WaitStateManager::of(*candidate).wait_next_)
        if (__atomic_load_n(&WaitStateManager::of(*candidate).wait_key_, __ATOMIC_RELAXED) == c.channel)
          oldest = candidate;
      c.process = oldest;
      c.next = nullptr;
      return;
    }
    while (c.process)
    {
      c.next = WaitStateManager::of(*c.process).wait_next_;
      if (__atomic_load_n(&WaitStateManager::of(*c.process).wait_key_, __ATOMIC_RELAXED) == c.channel)
      {
        return;
      }
      c.process = c.next;
    }
  }

  static bool found(Context &c) noexcept
  {
    return c.process != nullptr;
  }

  static void wake(Context &c) noexcept
  {
    xv::sync::ScopedLock process_guard(c.process->lock);
    unlink(c.bucket, *c.process);
    if (c.process->state == ProcessState::Sleeping)
    {
      c.owner.scheduler_.make_runnable.send(*c.process);
    }
    // The bucket lock pins the saved successor throughout traversal.
    c.process = c.next;
  }

  static void pollers(Context &c) noexcept
  {
    if (c.bucket.pollers)
    {
      detail::synchronize_kernel_mappings();
    }
    for (auto *entry = c.bucket.pollers; entry; entry = entry->next)
    {
      if (entry->channel == c.channel)
      {
        entry->owner->notify();
      }
    }
  }
  struct Scan;
  struct Wake;
  struct Pollers;
  using Graph = flow::graph<
      Scan, flow::types<flow::node<Scan, flow::action<&scan>,
                                   flow::branch<flow::condition<&found>, flow::go<Wake>,
                                                flow::go<Pollers>>>,
                        flow::node<Wake, flow::action<&wake>, flow::go<Scan>>,
                        flow::node<Pollers, flow::action<&pollers>, flow::stop>>>;
};

unsigned WaitChannels::index(void *channel)
{
  auto value = reinterpret_cast<unsigned long>(channel);
  return ((value >> 3) ^ (value >> 11)) % BucketCount;
}

void WaitChannels::initialize()
{
  timer_lock_.init("poll timers");
  for (auto &bucket : buckets_)
  {
    bucket.lock.init("wait channel");
  }
}

void WaitChannels::unlink(Bucket &bucket, Process &process)
{
  Process **link = &bucket.head;
  while (*link && *link != &process)
  {
    link = &WaitStateManager::of(*(*link)).wait_next_;
  }
  if (!*link)
  {
    detail::storage_fail("wait channel: missing registration");
  }
  *link = WaitStateManager::of(process).wait_next_;
  WaitStateManager::of(process).wait_next_ = nullptr;
  __atomic_store_n(&WaitStateManager::of(process).wait_key_, static_cast<void *>(nullptr), __ATOMIC_RELEASE);
  WaitStateManager::of(process).chan = nullptr;
  WaitStateManager::of(process).interruptible_ = false;
}

void WaitChannels::cancel(Process &process)
{
  auto *key = __atomic_load_n(&WaitStateManager::of(process).wait_key_, __ATOMIC_ACQUIRE);
  if (!key)
  {
    return;
  }
  CancelFlow::Context context{*this, process, key};
  (void)CancelFlow::Graph::run<0>(context);
}

void WaitChannels::prepare(Process &process, void *channel, bool interruptible)
{
  if (!channel)
  {
    detail::storage_fail("prepare_sleep: zero channel");
  }
  // Retire old membership before acquiring the new bucket and process locks.
  cancel(process);
  auto &bucket = buckets_[index(channel)];
  xv::sync::ScopedLock bucket_guard(bucket.lock);
  xv::sync::ScopedLock process_guard(process.lock);
  PrepareFlow::Context context{process, bucket, channel, interruptible};
  (void)PrepareFlow::Graph::run<0>(context);
}

void WaitChannels::wake(void *channel, bool one_process)
{
  if (!channel)
  {
    return;
  }
  auto &bucket = buckets_[index(channel)];
  xv::sync::ScopedLock bucket_guard(bucket.lock);
  WakeFlow::Context context{*this, bucket, channel, bucket.head};
  context.one_process = one_process;
  (void)WakeFlow::Graph::run<0>(context);
}
} // namespace xv::process
