module;
#include "kernel/routing/boundary/upper/kernel_work.h"
#include "kernel/io/filesystem_types.h"

module xv.process;

import :api;
import :credentials;
import :exec;
import :lifecycle;
import :poll_wait;

import :arch;
import :manager;
import xv.routes;
import xv.memory_routes;
import xv.runtime;
import xv.sync;

namespace xv::process
{
Credentials &current_credentials()
{
  return current()->credentials();
}

AddressSpace &current_address_space()
{
  return current()->memory();
}

AddressSpace *current_address_space_if_running()
{
  auto *task = current();
  return task ? task->user_address_space() : nullptr;
}

bool has_current_task()
{
  return current() != nullptr;
}

int running_thread_id()
{
  auto *task = current();
  return task ? task->thread_id() : 0;
}

bool current_filesystem_worker()
{
  auto *task = current();
  return task && task->filesystem_worker();
}

unsigned long current_kernel_stack()
{
  auto *task = current();
  return task ? task->kernel_stack() : 0;
}

unsigned current_cpu_lock_depth()
{
  return xv::sync::interrupt_depth();
}

void *current_cpu_identity()
{
  return xv::sync::hart_identity();
}

int load_current_executable(const void *bytes, unsigned long length, const char *path,
                            char *const *arguments, char *const *environment)
{
  return executable_loader().load_memory(*current(), bytes, length, path, arguments, environment);
}

void create_initial_process()
{
  internal::create_initial_process.send();
  account_created();
}

unsigned
reclaim_inactive_mappings() {
  return internal::reclaim_inactive_mappings.send();
}

int fork_process()
{
  int pid = internal::fork_process.send();
  if (pid > 0)
  {
    account_created();
  }
  return pid;
}

long
create_thread(unsigned long entry, unsigned long argument, unsigned long stack,
              unsigned long tls) {
  auto result = internal::create_thread.send(entry, argument, stack, tls);
  if (result > 0)
  {
    account_created();
  }
  return result;
}

int
join_thread(int tid, unsigned long result) {
  return internal::join_thread.send(tid, result);
}

int
wait_word(unsigned long address, unsigned expected, unsigned long deadline) {
  return internal::wait_word.send(address, expected, deadline);
}

int
signal_thread(int tid, int signal) {
  return internal::signal_thread.send(tid, signal);
}

int
wake_word(unsigned long address, unsigned count) {
  return internal::wake_word.send(address, count);
}

[[noreturn]]
void
exit_thread(unsigned long result) {
  internal::exit_thread.send(result);
  __builtin_unreachable();
}

[[noreturn]] void exit_process(int status)
{
  internal::exit_process.send(status, 0);
  __builtin_unreachable();
}

int wait(unsigned long address)
{
  return internal::wait.send(address);
}

int wait_for_child(int pid, unsigned long address, int options)
{
  return internal::waitpid.send(pid, address, options);
}

int kill(int pid)
{
  return internal::kill.send(pid);
}

int send_signal(int target, int signal)
{
  return internal::send_signal.send(target, signal);
}

void deliver_signals()
{
  internal::deliver_signals.send();
}

int set_signal_disposition(int signal, int action)
{
  return internal::set_signal_disposition.send(signal, action);
}

void post_terminal_interrupt(void *terminal, int signal)
{
  internal::post_terminal_interrupt.send(terminal, signal);
}

void service_signal_notifications()
{
  internal::service_signal_notifications.send();
}

void detach_terminal(void *terminal)
{
  internal::detach_terminal.send(terminal);
}

void *pin_controlling_terminal()
{
  return internal::pin_controlling_terminal.send();
}

int claim_terminal(void *terminal)
{
  return internal::claim_terminal.send(terminal);
}

int terminal_foreground(void *terminal)
{
  return internal::terminal_foreground.send(terminal);
}

int set_terminal_foreground(void *terminal, int group)
{
  return internal::set_terminal_foreground.send(terminal, group);
}

bool may_read_terminal(void *terminal)
{
  return internal::may_read_terminal.send(terminal);
}

int get_process_group()
{
  return internal::get_process_group.send();
}

int set_process_group(int pid, int group)
{
  return internal::set_process_group.send(pid, group);
}

int get_session(int pid)
{
  return internal::get_session.send(pid);
}

int create_session()
{
  return internal::create_session.send();
}

void prepare_sleep(void *channel) { internal::prepare_wait(channel, false); }

void prepare_interruptible_sleep(void *channel) { internal::prepare_wait(channel, true); }

void sleep() { internal::sleep_current(); }

void wakeup(void *channel)
{
  internal::wakeup.send(channel);
}

void wakeup_one(void *channel) { internal::wake_one.send(channel); }

PollWait make_poll_wait()
{
  return internal::create_poll_wait.send();
}

void wire_poll_routes() { internal::wire_poll_routes(); }

void wait_locked_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline)
{
  auto wait = make_poll_wait();
  wait.watch(channel);
  wait.set_deadline(deadline);
  lock.release();
  wait.sleep();
  lock.acquire();
}

void wait_for_generation(unsigned long &generation, unsigned long observed, unsigned long deadline)
{
  auto wait = make_poll_wait();
  // Subscribing before the comparison also covers a wakeup before sleep.
  wait.watch(&generation);
  if (deadline != ~0UL)
  {
    wait.set_deadline(deadline);
  }
  if (__atomic_load_n(&generation, __ATOMIC_ACQUIRE) == observed)
  {
    wait.sleep();
  }
}

void poll_timer_tick(unsigned long milliseconds)
{
  internal::expire_timers.send(milliseconds);
}

unsigned long next_timer_deadline()
{
  return internal::next_timer.send();
}

void create_kernel_task(const char *name, xv::routes::KernelWork work)
{
  internal::create_kernel_task.send(name, work);
}

void dump()
{
  internal::dump.send();
}

int copy_in(void *destination, bool user, unsigned long source, unsigned long count)
{
  if (user)
  {
    return xv::routes::vm_copy_in.send(current()->memory(), destination, source, count);
  }
  xv::runtime::move(destination, reinterpret_cast<const void *>(source), count);
  return 0;
}

int copy_out(bool user, unsigned long destination, const void *source,
             unsigned long count)
{
  if (user)
  {
    return xv::routes::vm_copy_out.send(current()->memory(), destination, source, count);
  }
  xv::runtime::move(reinterpret_cast<void *>(destination), source, count);
  return 0;
}

bool
snapshot_thread_after(int after, int pid, ThreadInfo &result) {
  return internal::snapshot_thread_after.send(after, pid, result);
}

bool snapshot_after(int after, ProcessInfo &result)
{
  return internal::snapshot_after.send(after, result);
}

bool inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector)
{
  return internal::inspect_exec.send(pid, field, result, inspector);
}

int inspect_files(int pid, xv::fs::FileInfo *entries, unsigned capacity, unsigned inspector)
{
  return internal::inspect_files.send(pid, entries, capacity, inspector);
}
} // namespace xv::process
