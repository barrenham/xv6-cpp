module;
#include "kernel/io/scheduler_task.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/services/process/boundary/status.h"
module xv.process:lifecycle.internal.descriptor;

import :arch;
import xv.sync;
import :task_tokens;
import :manager;
import :exec;
import :signals;
import :credentials;

namespace xv::process
{
using xv::memory::AddressSpace;

using ProcessInfo = xv::process_abi::ProcessInfo;
using ThreadInfo = xv::process_abi::ThreadInfo;

enum class ProcessState
{
  Unused,
  Used,
  Sleeping,
  Runnable,
  Running,
  Stopped,
  Zombie,
  ThreadZombie
};

class Process;

class Process final
{
public:

  ~Process() = default;
  Process(const Process &) = delete;
  Process &operator=(const Process &) = delete;

  ProcessToken task_token() const { return records_->identity(); }

  int
  id() const {
    const auto *resources = ThreadStateManager::of(*this).resources_;
    return resources ? resources->group_pid : (pid > 0 ? pid : 0);
  }

  Process &
  group_leader() {
    auto *resources = ThreadStateManager::of(*this).resources_;
    return resources && resources->leader ? *resources->leader : *this;
  }

  bool
  threaded_group() const {
    const auto *resources = ThreadStateManager::of(*this).resources_;
    return resources && __atomic_load_n(&resources->threaded, __ATOMIC_ACQUIRE);
  }

  bool
  group_exit_requested() const {
    const auto *resources = ThreadStateManager::of(*this).resources_;
    return resources && __atomic_load_n(&resources->exit_request, __ATOMIC_ACQUIRE);
  }

  bool
  exec_stopped() const {
    const auto *resources = ThreadStateManager::of(*this).resources_;
    const auto owner = resources ? __atomic_load_n(&resources->exec_owner, __ATOMIC_ACQUIRE) : 0;
    return owner && owner != pid;
  }

  bool prepare_exec();
  void finish_exec();
  void request_group_exit(int status, int signal);

  int
  thread_id() const {
    return pid;
  }

  const char *debug_name() const
  {
    return name;
  }

  void set_name(const char *label);

  void
  mark_filesystem_worker() {
    TaskFilesManager::of(*this).filesystem_worker_ = true;
  }

  bool
  filesystem_worker() const {
    return TaskFilesManager::of(*this).filesystem_worker_;
  }
  bool is_killed() const;
  void request_kill();
  int termination_status(int *signal = nullptr) const;
  int signal_action(int signal, unsigned long action, unsigned long old,
                    unsigned long restorer);
  int signal_mask(int how, unsigned long set, unsigned long old);
  int signal_pending(unsigned long set);
  int signal_suspend(unsigned long set);
  unsigned long signal_return();
  void begin_system_call();
  long finish_system_call(unsigned flags, unsigned long argument, long result);

  inline bool stop_requested() const
  {
    return SignalStateManager::of(*this).pending_signals_.stopping_signal() != 0;
  }

  int pin_cpu(int index);
  xv::scheduling::Task *scheduling_task() const { return ExecutionStateManager::of(*this).scheduling_task_; }

  unsigned long kernel_stack() const
  {
    return ExecutionStateManager::of(*this).kstack;
  }

  unsigned long trap_frame_address() const;

  TrapFrame *registers()
  {
    return ExecutionStateManager::of(*this).trapframe;
  }

  AddressSpace &memory()
  {
    return *ThreadStateManager::of(*this).resources_->memory;
  }

  AddressSpace *user_address_space() const
  {
    const auto *resources = ThreadStateManager::of(*this).resources_;
    return resources ? resources->memory : nullptr;
  }

  const AddressSpace &memory() const
  {
    return *ThreadStateManager::of(*this).resources_->memory;
  }

  Credentials &credentials()
  {
    return ThreadStateManager::of(*this).resources_->credentials;
  }

  const Credentials &credentials() const
  {
    return ThreadStateManager::of(*this).resources_->credentials;
  }

  CredentialState credential_snapshot() const
  {
    return ThreadStateManager::of(*this).resources_ ? credentials().snapshot() : CredentialState{};
  }

  xv::fs::ProcessFiles &file_context()
  {
    return *ThreadStateManager::of(*this).resources_->files;
  }

  // Borrow for this system call; pins survive another thread closing the FD.
  xv::fs::File *pin_file(int descriptor);
  void clear_file_pins();

  bool create_image(AddressSpace &image, bool describe = true);
  void commit_image(AddressSpace &image, unsigned long entry, unsigned long stack,
                    unsigned long arguments, const char *path,
                    unsigned long environment = 0, ExecSnapshot *snapshot = nullptr);

private:

  struct CommitFlow;
  struct FirstReturnFlow;

  struct SignalActionFlow;
  struct SignalMaskFlow;
  struct SignalSuspendFlow;
  struct EnterSignalFlow;
  struct ReturnSignalFlow;

  bool enter_signal_handler();
  constexpr Process() = default;
  const TaskRecordBindings &task_records() const { return *records_; }
  template <class, TaskRecordSlot> friend class TaskRecordManager;
  friend class ProcessManager;
  friend class ProcessStore;
  friend class WaitChannels;
  friend class PollWait;
  friend class ExecutionService;
  friend void first_return();

  mutable xv::sync::SpinLock lock;
  ProcessState state = ProcessState::Unused;
  int pid = 0;
  char name[16]{};
  TaskRecordBindings *records_ = nullptr;
};

} // namespace xv::process
