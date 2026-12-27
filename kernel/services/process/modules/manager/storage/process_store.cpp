module;
#include "kernel/io/scheduler_task.h"
#include "kernel/core/support/placement_new.hpp"

module xv.process:manager.storage.process_store;
import :manager;
import :lifecycle;
import :arch;
import :manager.groups.membership;
import :manager.wait.records;
import :task_tokens;
import :manager.storage;
import :manager.families.record;
import :manager.storage.platform;

namespace xv::process
{
Process *ProcessStore::construct(void *storage, int pid, TaskRecordBindings &records)
{
  auto *process = new (storage) Process{};
  process->lock.init("process");
  process->lock.acquire();
  process->state = ProcessState::Used;
  process->pid = pid;
  process->records_ = &records;
  return process;
}

void *ProcessStore::storage_node(const Process &process)
{
  return process.records_->owner_;
}

bool ProcessStore::has_pid(const Process &process, int pid)
{
  return process.state != ProcessState::Unused && process.pid == pid;
}

void ProcessStore::destroy(Process &process)
{
  detail::destroy_scheduling_task(*ExecutionStateManager::of(process).scheduling_task_);
  process.~Process();
}

void ProcessStore::lock(Process &process)
{
  process.lock.acquire();
}

void ProcessStore::unlock(Process &process)
{
  process.lock.release();
}

void ProcessStore::retire(Process &process, const FamilyRecord &family)
{
  if (registered(process) || MembershipManager::of(process).registered() ||
      !family.detached() || WaitStateManager::of(process).word_waiting_ || WaitStateManager::of(process).poll_slots_ ||
      !process.lock.holding() || process.state == ProcessState::Running ||
      process.state == ProcessState::Runnable ||
      process.state == ProcessState::Sleeping || process.state == ProcessState::Stopped ||
      !detail::scheduling_task_retirable(*ExecutionStateManager::of(process).scheduling_task_))
  {
    detail::storage_fail("process store: retiring a live process");
  }
  process.state = ProcessState::Unused;
  process.lock.release();
}

bool ProcessStore::registered(const Process &process)
{
  return __atomic_load_n(&WaitStateManager::of(process).wait_key_, __ATOMIC_ACQUIRE) != nullptr;
}

void ProcessStore::set_stack(Process &process, unsigned long address)
{
  ExecutionStateManager::of(process).kstack = address;
}
} // namespace xv::process
