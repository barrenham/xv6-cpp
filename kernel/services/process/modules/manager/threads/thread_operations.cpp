module;
#include "kernel/routing/boundary/contracts/bound_request.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/io/posix_errno.h"
#include "kernel/services/process/boundary/signal.h"
module xv.process:manager.threads;
import :manager.records;
import :signals;
import :manager.groups.membership;
import :exec;
import :arch;
import :lifecycle;
import :manager;
import xv.vm_types;
import xv.routes;
import xv.memory_routes;
import xv.kernel_services;
import :manager.internal.coordinator;
import xv.runtime;
import xv.print;

namespace xv::process
{
bool internal::create_process_image(Process &process, AddressSpace &image, bool describe)
{
  const auto &thread = ThreadStateManager::of(process);
  return xv::routes::vm_create.send(image, process.registers(), thread.resources_->user_info,
                                    thread.thread_slot_, describe);
}

long
ProcessManager::create_thread(unsigned long entry, unsigned long argument,
                              unsigned long stack, unsigned long tls) {
  auto &parent = *current();
  if (!entry || stack < 16 || stack >= MAXVA || stack % 16)
  {
    return -EINVAL;
  }
  auto executable =
      xv::routes::vm_handle_fault.send(internal::address_space(parent), entry, xv::memory::FaultAccess::Execute).result;
  if (executable != xv::memory::FaultResult::Resolved &&
      executable != xv::memory::FaultResult::AlreadyMapped)
  {
    return -EFAULT;
  }
  unsigned long empty[2]{};
  if (xv::routes::vm_copy_out.send(internal::address_space(parent), stack - sizeof(empty), empty, sizeof(empty)) < 0)
  {
    return -EFAULT;
  }
  auto &resources = *ThreadStateManager::of(parent).resources_;
  unsigned slot = 1;
  wait_lock_.acquire();
  while (slot < THREAD_FRAME_SLOTS && (resources.slots & (1U << slot)))
  {
    ++slot;
  }
  if (slot == THREAD_FRAME_SLOTS || parent.group_exit_requested() ||
      resources.exec_owner)
  {
    wait_lock_.release();
    return -EAGAIN;
  }
  resources.slots |= 1U << slot;
  ++resources.creating;
  __atomic_add_fetch(&resources.references, 1U, __ATOMIC_RELAXED);
  __atomic_store_n(&resources.threaded, true, __ATOMIC_RELEASE);
  wait_lock_.release();

  auto *child = allocate(ImageKind::Thread);
  if (!child)
  {
    wait_lock_.acquire();
    resources.slots &= ~(1U << slot);
    --resources.creating;
    wakeup(&resources);
    __atomic_sub_fetch(&resources.references, 1U, __ATOMIC_ACQ_REL);
    wait_lock_.release();
    return -EAGAIN;
  }
  // Transfer the group reference reserved before allocating this task.
  ThreadStateManager::of(*child).resources_ = &resources;
  ThreadStateManager::of(*child).thread_slot_ = slot;
  SignalStateManager::of(*child).pending_signals_.share_dispositions(SignalStateManager::of(parent).pending_signals_);
  ExecStateManager::of(*child).exec_snapshot_.inherit(ExecStateManager::of(parent).exec_snapshot_);
  TaskFilesManager::of(*child).filesystem_worker_ = TaskFilesManager::of(parent).filesystem_worker_;
  child->replace_name(xv::routes::characters_retain.send(parent.name_));
  *ExecutionStateManager::of(*child).trapframe = *ExecutionStateManager::of(parent).trapframe;
  ExecutionStateManager::of(*child).trapframe->epc = entry;
  ExecutionStateManager::of(*child).trapframe->sp = stack;
  ExecutionStateManager::of(*child).trapframe->tp = tls;
  ExecutionStateManager::of(*child).trapframe->ra = ~0UL;
  ExecutionStateManager::of(*child).trapframe->a0 = argument;
  ExecutionStateManager::of(*child).trapframe->a1 = 0;
  child->lock.release();

  xv::routes::vm_enable_concurrency.send(*resources.memory);
  bool mapped = xv::routes::vm_map_thread_frame.send(*resources.memory, slot, ExecutionStateManager::of(*child).trapframe);
  wait_lock_.acquire();
  if (!mapped || parent.group_exit_requested() || resources.exec_owner)
  {
    wait_lock_.release();
    if (mapped && !xv::routes::vm_unmap_thread_frame.send(*resources.memory, slot, ExecutionStateManager::of(*child).trapframe))
    {
      xv::print::panic("thread: rollback frame");
    }
    wait_lock_.acquire();
    child->lock.acquire();
    reap(child);
    --resources.creating;
    wakeup(&resources);
    wait_lock_.release();
    return -EAGAIN;
  }
  child->lock.acquire();
  resources.threads[slot] = child;
  --resources.creating;
  wakeup(&resources);
  ++resources.live;
  const int tid = child->pid;
  scheduler_.make_runnable.send(*child);
  child->lock.release();
  wait_lock_.release();
  return tid;
}

int
ProcessManager::signal_thread(int tid, int signal) {
  if (signal && !supported_signal(signal))
  {
    return -EINVAL;
  }
  auto &caller = *current();
  wait_lock_.acquire();
  Process *target = nullptr;
  for (auto *thread : ThreadStateManager::of(caller).resources_->threads)
  {
    if (thread && thread->pid == tid)
    {
      target = thread;
      break;
    }
  }
  if (!target)
  {
    wait_lock_.release();
    return -ESRCH;
  }
  target->lock.acquire();
  bool alive = target->state != ProcessState::Unused &&
               target->state != ProcessState::Zombie &&
               target->state != ProcessState::ThreadZombie;
  if (alive && signal)
  {
    if (signal == SIGKILL)
    {
      target->request_group_exit(SIGNAL_EXIT_STATUS(SIGKILL), SIGKILL);
    }
    if (signal == SIGSTOP)
    {
      SignalStateManager::of(*target).pending_signals_.post_process(signal);
    }
    else
    {
      // Continue resumes the group; its caught handler still targets this task.
      if (signal == SIGCONT)
      {
        SignalStateManager::of(*target).pending_signals_.post_process(signal, false);
      }
      SignalStateManager::of(*target).pending_signals_.post(signal);
    }
  }
  target->lock.release();
  wait_lock_.release();
  if (alive && signal)
  {
    wake_signal_waiters();
  }
  return alive ? 0 : -ESRCH;
}

int
ProcessManager::join_thread(int tid, unsigned long result_address) {
  auto &caller = *current();
  auto &resources = *ThreadStateManager::of(caller).resources_;
  if (tid == caller.pid)
  {
    return -EDEADLK;
  }
  wait_lock_.acquire();
  Process *target = nullptr;
  for (auto *thread : resources.threads)
  {
    if (thread && thread->pid == tid)
    {
      target = thread;
      break;
    }
  }
  if (!target || ThreadStateManager::of(*target).thread_joined_ ||
      (ThreadStateManager::of(*target).thread_joiner_ && ThreadStateManager::of(*target).thread_joiner_ != caller.pid))
  {
    wait_lock_.release();
    return target ? -EINVAL : -ESRCH;
  }
  // Both join ownership and the wait-for chain are protected by the family lock.
  auto *link = target;
  for (unsigned n = 0; n < THREAD_FRAME_SLOTS && ThreadStateManager::of(*link).joining_tid_; ++n)
  {
    if (ThreadStateManager::of(*link).joining_tid_ == caller.pid)
    {
      wait_lock_.release();
      return -EDEADLK;
    }
    Process *next = nullptr;
    for (auto *thread : resources.threads)
    {
      if (thread && thread->pid == ThreadStateManager::of(*link).joining_tid_)
      {
        next = thread;
        break;
      }
    }
    if (!next)
    {
      break;
    }
    link = next;
  }
  ThreadStateManager::of(*target).thread_joiner_ = caller.pid;
  ThreadStateManager::of(caller).joining_tid_ = tid;
  unsigned long value = 0;
  for (;;)
  {
    target->lock.acquire();
    bool done = target->state == ProcessState::ThreadZombie;
    value = ThreadStateManager::of(*target).thread_result_;
    target->lock.release();
    if (done)
    {
      break;
    }
    if (caller.is_killed())
    {
      ThreadStateManager::of(*target).thread_joiner_ = 0;
      ThreadStateManager::of(caller).joining_tid_ = 0;
      wait_lock_.release();
      return -EINTR;
    }
    internal::prepare_wait(&resources, true);
    wait_lock_.release();
    internal::sleep_current();
    wait_lock_.acquire();
  }
  wait_lock_.release();
  // No family or target lock may span a user copy or translation quiescence.
  if (result_address &&
      xv::routes::vm_copy_out.send(internal::address_space(caller), result_address, &value, sizeof(value)) < 0)
  {
    wait_lock_.acquire();
    ThreadStateManager::of(*target).thread_joiner_ = 0;
    ThreadStateManager::of(caller).joining_tid_ = 0;
    wait_lock_.release();
    return -EFAULT;
  }
  if (target != resources.leader &&
      !xv::routes::vm_unmap_thread_frame.send(*resources.memory, ThreadStateManager::of(*target).thread_slot_, ExecutionStateManager::of(*target).trapframe))
  {
    xv::print::panic("thread: joined frame");
  }
  wait_lock_.acquire();
  ThreadStateManager::of(caller).joining_tid_ = 0;
  ThreadStateManager::of(*target).thread_joined_ = true;
  ThreadStateManager::of(*target).thread_joiner_ = 0;
  if (target != resources.leader)
  {
    target->lock.acquire();
    reap(target);
  }
  wait_lock_.release();
  return 0;
}

void
ProcessManager::report_group_stop(Process &source) {
  if (source.group_exit_requested())
  {
    return;
  }
  auto &resources = *ThreadStateManager::of(source).resources_;
  if (!resources.live ||
      __atomic_load_n(&resources.stopped, __ATOMIC_ACQUIRE) != resources.live ||
      !SignalStateManager::of(source).pending_signals_.group_stop_signal())
  {
    return;
  }
  bool expected = false;
  if (!__atomic_compare_exchange_n(&resources.stop_reported, &expected, true, false,
                                   __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
  {
    return;
  }
  auto &leader = *resources.leader;
  if (&leader != &source)
  {
    leader.lock.acquire();
  }
  auto signal = SignalStateManager::of(source).pending_signals_.group_stop_signal();
  if (signal)
  {
    SignalStateManager::of(leader).stop_signal_ = signal;
    families_.report_stop(leader);
    queue_child_notification(leader);
  }
  else
  {
    __atomic_store_n(&resources.stop_reported, false, __ATOMIC_RELEASE);
  }
  if (&leader != &source)
  {
    leader.lock.release();
  }
}

[[noreturn]]
void
ProcessManager::exit_thread(unsigned long result) {
  auto &thread = *current();
  auto &resources = *ThreadStateManager::of(thread).resources_;
  if (resources.leader == initial_)
  {
    xv::print::panic("init thread exiting");
  }
  if (SignalStateManager::of(thread).pending_signals_.deactivate())
  {
    wake_signal_waiters(false);
  }
  waits_.cancel(thread);
  internal::clear_file_pins(thread);
  wait_lock_.acquire();
  __atomic_store_n(&resources.threaded, true, __ATOMIC_RELEASE);
  if (!resources.live)
  {
    xv::print::panic("thread: live count");
  }
  const bool last = !--resources.live;
  ThreadStateManager::of(thread).thread_result_ = result;
  if (!last)
  {
    thread.lock.acquire();
    thread.state = ProcessState::ThreadZombie;
    report_group_stop(thread);
    wait_lock_.release();
    wakeup(&resources);
    scheduler_.suspend.send();
    xv::print::panic("thread: zombie returned");
  }
  wait_lock_.release();

  auto &leader = *resources.leader;
  groups_.exit_terminal(MembershipManager::of(leader));
  xv::routes::vm_close_file_mappings.send(*resources.memory);
  xv::routes::fs_close_process_files.send(*resources.files);
  xv::routes::ipc_collect_deferred_socket_cycles.send();

  wait_lock_.acquire();
  reparent(&leader);
  if (auto *parent = families_.parent(leader))
  {
    wakeup(families_.wait_channel(*parent));
  }
  auto request = __atomic_load_n(&resources.exit_request, __ATOMIC_ACQUIRE);
  if (&thread != &leader)
  {
    leader.lock.acquire();
  }
  thread.lock.acquire();
  ThreadStateManager::of(leader).xstate = request ? static_cast<int>(static_cast<unsigned>(request >> 16)) : 0;
  ThreadStateManager::of(leader).exit_signal_ = request ? (request >> 1) & 127 : 0;
  if (&thread != &leader)
  {
    thread.state = ProcessState::ThreadZombie;
  }
  leader.state = ProcessState::Zombie;
  post_child_signal(leader);
  if (&thread != &leader)
  {
    leader.lock.release();
  }
  wait_lock_.release();
  scheduler_.suspend.send();
  xv::print::panic("thread: last exit returned");
}

void
ProcessManager::reap_group_workers(Process &leader) {
  auto *resources = ThreadStateManager::of(leader).resources_;
  if (!resources || !__atomic_load_n(&resources->threaded, __ATOMIC_ACQUIRE))
  {
    return;
  }
  for (unsigned slot = 1; slot < THREAD_FRAME_SLOTS; ++slot)
  {
    auto *thread = resources->threads[slot];
    if (!thread)
    {
      continue;
    }
    thread->lock.acquire();
    if (thread->state != ProcessState::ThreadZombie)
    {
      xv::print::panic("thread: reap live worker");
    }
    if (!xv::routes::vm_unmap_thread_frame.send(*resources->memory, slot, ExecutionStateManager::of(*thread).trapframe))
    {
      xv::print::panic("thread: reaped frame");
    }
    reap(thread);
  }
}

bool
ProcessManager::prepare_exec() {
  auto &caller = *current();
  auto &resources = *ThreadStateManager::of(caller).resources_;
  wait_lock_.acquire();
  if (resources.exec_owner || caller.group_exit_requested())
  {
    wait_lock_.release();
    return false;
  }
  __atomic_store_n(&resources.exec_owner, caller.pid, __ATOMIC_RELEASE);
  wait_lock_.release();
  wake_signal_waiters(false);
  wait_lock_.acquire();
  while (resources.live != 1 || resources.creating)
  {
    if (caller.group_exit_requested())
    {
      __atomic_store_n(&resources.exec_owner, 0, __ATOMIC_RELEASE);
      wait_lock_.release();
      return false;
    }
    internal::prepare_wait(&resources, true);
    wait_lock_.release();
    internal::sleep_current();
    wait_lock_.acquire();
  }
  wait_lock_.release();
  // live reaches one before a sibling switches off its kernel stack. Taking
  // that sibling's lock below also waits for the scheduler to finish switching.
  for (unsigned slot = 1; slot < THREAD_FRAME_SLOTS; ++slot)
  {
    auto *thread = resources.threads[slot];
    if (!thread || thread == &caller)
    {
      continue;
    }
    thread->lock.acquire();
    if (thread->state != ProcessState::ThreadZombie)
    {
      xv::print::panic("exec: live sibling");
    }
    thread->lock.release();
    if (!xv::routes::vm_unmap_thread_frame.send(*resources.memory, slot, ExecutionStateManager::of(*thread).trapframe))
    {
      xv::print::panic("exec: sibling frame");
    }
    wait_lock_.acquire();
    thread->lock.acquire();
    reap(thread);
    wait_lock_.release();
  }
  if (resources.leader != &caller)
  {
    xv::sync::ScopedLock guard(resources.leader->lock);
    if (resources.leader->state != ProcessState::ThreadZombie)
    {
      xv::print::panic("exec: live leader");
    }
    ThreadStateManager::of(*resources.leader).thread_joined_ = true;
    ThreadStateManager::of(*resources.leader).thread_joiner_ = 0;
  }
  ThreadStateManager::of(caller).thread_joiner_ = ThreadStateManager::of(caller).joining_tid_ = 0;
  return true;
}

void
ProcessManager::finish_exec() {
  auto &caller = *current();
  auto &leader = caller.group_leader();
  if (&leader != &caller)
  {
    xv::sync::ScopedLock guard(leader.lock);
    ExecStateManager::of(leader).exec_snapshot_.inherit(ExecStateManager::of(caller).exec_snapshot_);
    leader.replace_name(xv::routes::characters_retain.send(caller.name_));
  }
  __atomic_store_n(&ThreadStateManager::of(caller).resources_->exec_owner, 0, __ATOMIC_RELEASE);
}
} // namespace xv::process
