module;
#include "kernel/io/scheduler_task.h"

module xv.process:manager.storage.process_store;
import :manager.records;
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
void ProcessStore::prepare(Process &process, ProcessToken token)
{
  process.lock.init("process");
  process.lock.acquire();
  process.state = ProcessState::Used;
  process.pid = token.task_id;
  process.serial_ = token.serial;
}

bool ProcessStore::has_pid(const Process &process, int pid)
{
  return process.state != ProcessState::Unused && process.pid == pid;
}

void ProcessStore::destroy_scheduling_task(Process &process)
{
  detail::destroy_scheduling_task(*ExecutionStateManager::of(process).scheduling_task_);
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
