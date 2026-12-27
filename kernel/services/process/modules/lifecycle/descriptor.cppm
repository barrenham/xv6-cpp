module;
#include "kernel/io/scheduler_task.h"
#include "kernel/io/characters.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/services/process/boundary/status.h"
module xv.process:lifecycle.internal.descriptor;

import :arch;
import xv.sync;
import :task_tokens;
import :manager;
import :exec;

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

class Process
{
public:

  ~Process() = default;
  Process(const Process &) = delete;
  Process &operator=(const Process &) = delete;

  ProcessToken task_token() const { return {serial_, pid}; }
  int id() const { return internal::process_id(*this); }
  Process &group_leader() { return internal::group_leader(*this); }
  bool threaded_group() const { return internal::threaded_group(*this); }
  bool group_exit_requested() const { return internal::group_exit_requested(*this); }
  bool exec_stopped() const { return internal::exec_stopped(*this); }

  bool prepare_exec();
  void finish_exec();
  void request_group_exit(int status, int signal);

  int
  thread_id() const {
    return pid;
  }

  const char *debug_name() const;

  void mark_filesystem_worker() { internal::mark_filesystem_worker(*this); }
  bool filesystem_worker() const { return internal::filesystem_worker(*this); }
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

  bool stop_requested() const { return internal::SignalOperations::stop_requested(*this); }

  int pin_cpu(int index);
  xv::scheduling::Task *scheduling_task() const { return internal::scheduling_task(*this); }
  unsigned long kernel_stack() const { return internal::kernel_stack(*this); }
  unsigned long trap_frame_address() const;
  TrapFrame *registers() { return internal::registers(*this); }

  bool create_image(AddressSpace &image, bool describe = true);
  void commit_image(AddressSpace &image, unsigned long entry, unsigned long stack,
                    unsigned long arguments, const char *path,
                    unsigned long environment = 0, ExecSnapshot *snapshot = nullptr);

private:

  struct CommitFlow;
  struct FirstReturnFlow;

  bool enter_signal_handler();
  constexpr Process() = default;
  friend class TaskRecordOwner;
  friend class internal::SignalOperations;
  friend class ProcessManager;
  friend class ProcessStore;
  friend class WaitChannels;
  friend class PollWait;
  friend class ExecutionService;
  friend void first_return();

  mutable xv::sync::SpinLock lock;
  ProcessState state = ProcessState::Unused;
  int pid = 0;
  static xv::characters::Handle allocate_name(const char *);
  void replace_name(xv::characters::Handle);  // Caller holds the task lock.
  void copy_name(char (&)[16]) const;
  xv::characters::Handle name_ = nullptr;
  unsigned long serial_ = 0;
};

} // namespace xv::process
