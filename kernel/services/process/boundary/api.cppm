module;
#include "kernel/io/filesystem_types.h"
#include "kernel/routing/boundary/upper/kernel_work.h"
module xv.process:api;

import :credentials;
import :exec;
import :lifecycle;
import :poll_wait;

namespace xv::process
{
void initialize();
void create_initial_process();
int fork_process();
AddressSpace &current_address_space();
AddressSpace *current_address_space_if_running();
bool has_current_task();
int running_thread_id();
bool current_filesystem_worker();
unsigned long current_kernel_stack();
unsigned current_cpu_lock_depth();
void *current_cpu_identity();
int load_current_executable(const void *, unsigned long, const char *,
                            char *const *, char *const *);
Credentials &current_credentials();
xv::fs::ProcessFiles &file_context();
xv::fs::File *pin_current_file(int descriptor);
long create_thread(unsigned long entry, unsigned long argument, unsigned long stack,
                   unsigned long tls);
int join_thread(int tid, unsigned long result);
int signal_thread(int tid, int signal);
int wait_word(unsigned long address, unsigned expected, unsigned long deadline = 0);
int wake_word(unsigned long address, unsigned count);
[[noreturn]]
void exit_thread(unsigned long result);
[[noreturn]] void exit_process(int status);
int wait(unsigned long status_address);
int wait_for_child(int pid, unsigned long status_address, int options);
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
int get_process_group();
int set_process_group(int pid, int group);
int get_session(int pid);
int create_session();
unsigned reclaim_inactive_mappings();
void prepare_sleep(void *channel);
void prepare_interruptible_sleep(void *channel);
void sleep();
void wakeup(void *channel);
void wakeup_one(void *channel);
PollWait make_poll_wait();
void wire_poll_routes();
void wait_locked_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline);
void wait_for_generation(unsigned long &generation, unsigned long observed, unsigned long deadline);
void poll_timer_tick(unsigned long milliseconds);
unsigned long next_timer_deadline();
// Boot-only, permanent kernel task. It never enters user mode or accepts signals.
void create_kernel_task(const char *name, xv::routes::KernelWork work);
void dump();
bool snapshot_after(int after, ProcessInfo &result);
bool snapshot_thread_after(int after, int pid, ThreadInfo &result);
int inspect_files(int pid, xv::fs::FileInfo *entries, unsigned capacity, unsigned inspector = ~0U);
bool inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector = ~0U);
int copy_in(void *destination, bool user, unsigned long source, unsigned long count);
int copy_out(bool user, unsigned long destination, const void *source,
             unsigned long count);
} // namespace xv::process
