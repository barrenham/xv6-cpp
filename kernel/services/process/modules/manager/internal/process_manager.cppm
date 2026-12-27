module;
#include "kernel/io/filesystem_types.h"

#include "kernel/routing/boundary/upper/kernel_work.h"

module xv.process:manager.internal.coordinator;

import :lifecycle;
import :manager.storage;
import :scheduler_requests;
import :manager.wait;
import :manager.groups;
import :manager.families;
import xv.sync;

namespace xv::process
{
class ProcessManager final
{
public:

  constexpr ProcessManager(ProcessStore &store, SchedulerRequests scheduler,
                           WaitChannels &waits, ProcessGroups &groups)
      : store_(store), scheduler_(scheduler), waits_(waits), groups_(groups), families_(store)
  {
  }

  void initialize();
  void create_initial_process();
  void create_kernel_task(const char *name, xv::routes::KernelWork work);
  static void kernel_task_return();
  int fork_process();
  long create_thread(unsigned long entry, unsigned long argument, unsigned long stack,
                     unsigned long tls);
  int join_thread(int tid, unsigned long result);
  int signal_thread(int tid, int signal);
  bool prepare_exec();
  void finish_exec();
  int wait_word(unsigned long address, unsigned expected, unsigned long deadline = 0);
  int wake_word(unsigned long address, unsigned count);
  [[noreturn]]
  void exit_thread(unsigned long result);
  [[noreturn]] void exit_process(int status, int signal = 0);
  int wait(unsigned long status_address);
  int waitpid(int pid, unsigned long address, int options);
  int kill(int pid);
  int send_signal(int target, int signal);
  void deliver_signals();
  int set_signal_disposition(int signal, int action);
  void post_terminal_interrupt(void *terminal, int signal);
  void service_signal_notifications();
  void *pin_controlling_terminal();
  int claim_terminal(void *terminal);
  void detach_terminal(void *terminal);
  int terminal_foreground(void *terminal);
  int set_terminal_foreground(void *terminal, int group);
  bool may_read_terminal(void *terminal);
  void wakeup(void *channel);
  void dump();
  bool snapshot_after(int after, ProcessInfo &result);
  bool snapshot_thread_after(int after, int pid, ThreadInfo &result);
  unsigned reclaim_inactive_mappings();
  int inspect_files(int pid, xv::fs::FileInfo *entries, unsigned capacity, unsigned inspector = ~0U);
  bool inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector = ~0U);
  int get_process_group();
  int set_process_group(int pid, int group);
  int get_session(int pid);
  int create_session();
  void did_exec(Process &process);

private:

  struct WakeSignalFlow;
  struct SendPidSignalFlow;
  struct SendGroupSignalFlow;
  struct NotifyChildFlow;
  struct DeliverSignalFlow;

  struct KillFlow;
  struct InspectFlow;

  struct AllocateFlow;
  struct ReapFlow;
  struct InitialFlow;
  struct ForkFlow;
  struct ReparentFlow;
  struct ExitFlow;
  struct WaitFlow;

  void wake_for_signal(Process &process);
  void wake_signal_waiters(bool notify_children = true);
  void post_child_signal(Process &child); // caller holds wait_lock_, no parent lock
  void notify_child_events();
  int wait_child(int pid, unsigned long address, int options, bool encoded);
  bool child_notifications_ = false;
  bool signal_notifications_ = false;
  enum class ImageKind { Process, Fork, Thread };
  Process *allocate(ImageKind = ImageKind::Process, int parent_pid = 0);
  void reap(Process *process);
  void reap_group_workers(Process &leader);
  int allocate_pid();
  void reparent(Process *parent);
  void refresh_child_events(Process &child);
  void queue_child_notification(Process &child);
  void collect_child_notifications();
  void report_group_stop(Process &source);
  ProcessStore &store_;
  SchedulerRequests scheduler_;
  WaitChannels &waits_;
  ProcessGroups &groups_;
  ProcessFamiliesManager families_;
  Process *initial_ = nullptr;
  unsigned next_pid_ = 1;
  unsigned next_kernel_task_id_ = 1;
  xv::sync::SpinLock pid_lock_;
  xv::sync::SpinLock wait_lock_;
};

} // namespace xv::process
