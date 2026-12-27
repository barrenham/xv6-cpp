module;
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/scheduler_task.h"
#include "kernel/services/process/boundary/signal.h"
#include "kernel/services/process/boundary/status.h"

module xv.process:manager.records.access;
import :manager;
import :manager.records;
import :manager.records.owner;
import :lifecycle;
import :exec;
import :credentials;
import :signals;
import xv.sync;

namespace xv::process
{
const TaskRecordBindings &TaskRecordBindings::of(const Process &process)
{
  return static_cast<const TaskRecordOwner &>(process).records;
}
}

namespace xv::process::internal
{
namespace
{
const ProcessResources *resources(const Process &process)
{
  return ThreadStateManager::of(process).resources_;
}

unsigned long exit_request(const Process &process)
{
  const auto *group = resources(process);
  return group ? __atomic_load_n(&group->exit_request, __ATOMIC_ACQUIRE) : 0;
}
}

int process_id(const Process &process)
{
  const auto *group = resources(process);
  const int tid = process.thread_id();
  return group ? group->group_pid : (tid > 0 ? tid : 0);
}

Process &group_leader(Process &process)
{
  const auto *group = resources(process);
  return group && group->leader ? *group->leader : process;
}

bool threaded_group(const Process &process)
{
  const auto *group = resources(process);
  return group && __atomic_load_n(&group->threaded, __ATOMIC_ACQUIRE);
}

bool group_exit_requested(const Process &process) { return exit_request(process) != 0; }

bool exec_stopped(const Process &process)
{
  const auto *group = resources(process);
  const int owner = group ? __atomic_load_n(&group->exec_owner, __ATOMIC_ACQUIRE) : 0;
  return owner && owner != process.thread_id();
}

void request_group_exit(Process &process, int status, int signal)
{
  auto *group = ThreadStateManager::of(process).resources_;
  if (!group || !__atomic_load_n(&group->threaded, __ATOMIC_ACQUIRE))
    return;
  unsigned long expected = 0;
  const auto value = (static_cast<unsigned long>(static_cast<unsigned>(status)) << 16) |
                     (static_cast<unsigned long>(signal & 127) << 1) | 1UL;
  (void)__atomic_compare_exchange_n(&group->exit_request, &expected, value, false,
                                    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}

AddressSpace *user_address_space(const Process &process)
{
  const auto *group = resources(process);
  return group ? group->memory : nullptr;
}

AddressSpace &address_space(const Process &process) { return *resources(process)->memory; }

void inherit_credentials(Process &child, const Process &parent)
{
  ThreadStateManager::of(child).resources_->credentials.inherit(resources(parent)->credentials);
}

void apply_exec_credentials(Process &process, unsigned uid, unsigned gid, unsigned mode)
{
  ThreadStateManager::of(process).resources_->credentials.apply_exec(uid, gid, mode);
}

int set_credential_uid(Process &process, unsigned value, bool effective_only)
{
  return ThreadStateManager::of(process).resources_->credentials.set_uid(value, effective_only);
}

int set_credential_gid(Process &process, unsigned value, bool effective_only)
{
  return ThreadStateManager::of(process).resources_->credentials.set_gid(value, effective_only);
}

int set_credential_groups(Process &process, const unsigned *groups, unsigned count)
{
  return ThreadStateManager::of(process).resources_->credentials.set_groups(groups, count);
}

unsigned set_creation_mask(Process &process, unsigned mask)
{
  return ThreadStateManager::of(process).resources_->credentials.set_mask(mask);
}

CredentialState credential_snapshot(const Process &process)
{
  const auto *group = resources(process);
  return group ? group->credentials.snapshot() : CredentialState{};
}

xv::fs::ProcessFiles &file_context(Process &process)
{
  return *ThreadStateManager::of(process).resources_->files;
}

void mark_filesystem_worker(Process &process)
{
  TaskFilesManager::of(process).filesystem_worker_ = true;
}

bool filesystem_worker(const Process &process)
{
  return TaskFilesManager::of(process).filesystem_worker_;
}

xv::scheduling::Task *scheduling_task(const Process &process)
{
  return ExecutionStateManager::of(process).scheduling_task_;
}

unsigned long kernel_stack(const Process &process) { return ExecutionStateManager::of(process).kstack; }

unsigned long trap_frame_address(const Process &process)
{
  return THREAD_FRAME_ADDRESS(ThreadStateManager::of(process).thread_slot_);
}

TrapFrame *registers(Process &process) { return ExecutionStateManager::of(process).trapframe; }

Context &switch_context(Process &process) { return ExecutionStateManager::of(process).context; }

void begin_cpu_accounting(Process &process, unsigned long ticks)
{
  ExecutionStateManager::of(process).cpu_started_ = ticks;
}

void end_cpu_accounting(Process &process, unsigned long ticks)
{
  auto &execution = ExecutionStateManager::of(process);
  execution.cpu_ticks_ += ticks - execution.cpu_started_;
  execution.cpu_started_ = 0;
}

void reset_exec_signals(Process &process)
{
  auto &signals = SignalStateManager::of(process);
  signals.pending_signals_.on_exec();
  signals.signal_depth_ = 0;
  signals.suspended_mask_ = signals.suspend_restarted_ = false;
}

void save_exec_snapshot(Process &process, ExecSnapshot &snapshot)
{
  ExecStateManager::of(process).exec_snapshot_.swap(snapshot);
}

bool SignalOperations::stop_requested(const Process &process)
{
  return SignalStateManager::of(process).pending_signals_.stopping_signal() != 0;
}

bool SignalOperations::is_killed(const Process &process)
{
  xv::sync::ScopedLock guard(process.lock);
  auto &signals = SignalStateManager::of(process);
  if (signals.pending_signals_.caught_signal())
    signals.syscall_interrupted_ = true;
  return signals.killed != 0 || exec_stopped(process) || group_exit_requested(process) ||
         signals.pending_signals_.interrupting();
}

void SignalOperations::request_kill(Process &process)
{
  xv::sync::ScopedLock guard(process.lock);
  SignalStateManager::of(process).killed = 1;
}

int SignalOperations::termination_status(const Process &process, int *selected)
{
  xv::sync::ScopedLock guard(process.lock);
  const auto request = exit_request(process);
  if (request)
  {
    if (selected)
      *selected = (request >> 1) & 127;
    return static_cast<int>(static_cast<unsigned>(request >> 16));
  }
  const auto &signals = SignalStateManager::of(process);
  const int signal = signals.pending_signals_.terminating_signal();
  if (selected)
    *selected = signal;
  return signal ? SIGNAL_EXIT_STATUS(signal) : (signals.killed ? -1 : 0);
}
}
