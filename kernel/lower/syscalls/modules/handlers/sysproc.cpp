module;
#include "kernel/services/process/boundary/status.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/core/support/flow.h"

#include "kernel/core/support/types.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/scheduler.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/support/param.h"
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/core/memory/paging/vm.h"

export module xv.syscall.processes;
import xv.memory_routes;
import xv.kernel_services;


import xv.arch;

import xv.runtime;

import xv.syscall.arguments;
import xv.routes;
import xv.sync;

namespace xv::syscall
{

uint64 sys_exit(void)
{
  int n;
  argument_integer(0, &n);
  xv::routes::process_exit_process.from_lower(n);
  return 0; // not reached
}

uint64
sys_schedctl() {
  int operation, kind;
  uint64 address;
  argument_integer(0, &operation);
  argument_integer(1, &kind);
  argument_address(2, &address);
  if (operation == XV_SCHED_SET)
  {
    if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0) return -EPERM;
    if (kind < 0 || kind > XV_SCHED_MLFQ || address) return -EINVAL;
    return xv::routes::scheduler_select.from_lower(kind)
               ? 0 : -EBUSY;
  }
  if (operation == XV_SCHED_INSTALL || operation == XV_SCHED_USE_PROFILE ||
      operation == XV_SCHED_REMOVE_PROFILE)
  {
    if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0) return -EPERM;
    if (operation == XV_SCHED_INSTALL)
    {
      if (kind) return -EINVAL;
      xv_scheduler_profile profile{};
      if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), &profile, address, sizeof(profile)) < 0)
        return -EFAULT;
      return xv::routes::scheduler_install.from_lower(profile);
    }
    if (kind <= 0 || address) return -EINVAL;
    return xv::routes::scheduler_profile.from_lower(operation, kind);
  }
  if (operation != XV_SCHED_GET || kind) return -EINVAL;
  xv_scheduler_status status{};
  status.size = sizeof(status);
  xv::routes::scheduler_status.from_lower(status.policy, status.changes, status.ready,
                                  status.running);
  return xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), address, &status, sizeof(status)) < 0 ? -EFAULT : 0;
}

uint64 sys_getpid(void)
{
  return xv::routes::process_task_id.from_lower();
}

uint64
sys_gettid() {
  return xv::routes::process_task_thread_id.from_lower();
}

uint64
sys_thread_create() {
  uint64 entry, argument, stack, tls;
  argument_address(0, &entry);
  argument_address(1, &argument);
  argument_address(2, &stack);
  argument_address(3, &tls);
  return xv::routes::process_create_thread.from_lower(entry, argument, stack, tls);
}

uint64
sys_thread_join() {
  int tid;
  uint64 result;
  argument_integer(0, &tid);
  argument_address(1, &result);
  return xv::routes::process_join_thread.from_lower(tid, result);
}

uint64
sys_thread_exit() {
  uint64 result;
  argument_address(0, &result);
  xv::routes::process_exit_thread.from_lower(result);
  __builtin_unreachable();
}

uint64
sys_thread_word_wait() {
  uint64 address;
  int expected;
  argument_address(0, &address);
  argument_integer(1, &expected);
  return xv::routes::process_wait_word.from_lower(address, static_cast<unsigned>(expected), 0);
}

uint64
sys_thread_word_timedwait() {
  uint64 address, deadline;
  int expected;
  argument_address(0, &address);
  argument_integer(1, &expected);
  argument_address(2, &deadline);
  if (!deadline)
  {
    return -EINVAL;
  }
  return xv::routes::process_wait_word.from_lower(address, static_cast<unsigned>(expected), deadline);
}

uint64
sys_thread_word_wake() {
  uint64 address;
  int count;
  argument_address(0, &address);
  argument_integer(1, &count);
  if (count < 0)
  {
    return -EINVAL;
  }
  return xv::routes::process_wake_word.from_lower(address, static_cast<unsigned>(count));
}

uint64
sys_thread_signal() {
  int tid, signal;
  argument_integer(0, &tid);
  argument_integer(1, &signal);
  return xv::routes::process_signal_thread.from_lower(tid, signal);
}

uint64
sys_sched_yield(void) {
  xv::routes::process_yield.from_lower();
  return 0;
}

uint64 sys_sigaction()
{
  int signal;
  uint64 action, old, restorer;
  argument_integer(0, &signal);
  argument_address(1, &action);
  argument_address(2, &old);
  argument_address(3, &restorer);
  return xv::routes::process_task_signal_action.from_lower(signal, action, old, restorer);
}

uint64 sys_sigprocmask()
{
  int how;
  uint64 set, old;
  argument_integer(0, &how);
  argument_address(1, &set);
  argument_address(2, &old);
  return xv::routes::process_task_signal_mask.from_lower(how, set, old);
}

uint64 sys_sigpending()
{
  uint64 set;
  argument_address(0, &set);
  return xv::routes::process_task_signal_pending.from_lower(set);
}

uint64 sys_sigsuspend()
{
  uint64 set;
  argument_address(0, &set);
  return xv::routes::process_task_signal_suspend.from_lower(set);
}

uint64 sys_sigreturn()
{
  return xv::routes::process_task_signal_return.from_lower();
}

uint64 sys_sigdisposition(void)
{
  int signal, action;
  argument_integer(0, &signal);
  argument_integer(1, &action);
  return xv::routes::process_set_signal_disposition.from_lower(signal, action);
}

uint64 sys_sigsend(void)
{
  int target, signal;
  argument_integer(0, &target);
  argument_integer(1, &signal);
  return xv::routes::process_send_signal.from_lower(target, signal);
}

uint64 sys_getpgrp(void)
{
  return xv::routes::process_get_process_group.from_lower();
}

uint64 sys_setpgid(void)
{
  int pid, group;
  argument_integer(0, &pid);
  argument_integer(1, &group);
  return xv::routes::process_set_process_group.from_lower(pid, group);
}

uint64 sys_getsid(void)
{
  int pid;
  argument_integer(0, &pid);
  return xv::routes::process_get_session.from_lower(pid);
}

uint64 sys_setsid(void)
{
  return xv::routes::process_create_session.from_lower();
}

uint64 sys_fork(void)
{
  return xv::routes::process_fork_process.from_lower();
}

uint64 sys_waitpid(void)
{
  int pid, options;
  uint64 address;
  argument_integer(0, &pid);
  argument_address(1, &address);
  argument_integer(2, &options);
  return xv::routes::process_wait_for_child.from_lower(pid, address, options);
}

uint64 sys_wait(void)
{
  uint64 p;
  argument_address(0, &p);
  return xv::routes::process_wait.from_lower(p);
}

uint64 sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argument_integer(0, &n);
  argument_integer(1, &t);

  if (xv::routes::vm_resize.from_lower(xv::routes::process_memory_from_lower(), n, t == SBRK_EAGER || n < 0, &addr) < 0)
  {
    return -1;
  }
  return addr;
}

uint64 sys_pause(void)
{
  int count;
  argument_integer(0, &count);
  return xv::routes::timer_pause.from_lower(count);
}

#ifdef LAB_PGTBL
uint64 sys_vmprint(void)
{
  xv::routes::memory_print_page_table.from_lower(xv::routes::vm_page_table.from_lower(xv::routes::process_memory_from_lower()));
  return 0;
}
#endif

#ifdef LAB_PGTBL
uint64 sys_pgaccess(void)
{
  uint64 base, out;
  int npages;
  argument_address(0, &base);
  argument_integer(1, &npages);
  argument_address(2, &out);
  return xv::routes::vm_sample_access.from_lower(xv::routes::process_memory_from_lower(), base, npages, out);
}
#endif

uint64 sys_kill(void)
{
  int pid;

  argument_integer(0, &pid);
  return xv::routes::process_kill.from_lower(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64 sys_uptime(void)
{
  return xv::routes::timer_uptime.from_lower();
}

#ifdef LAB_LOCK
uint64 sys_cpupin(void)
{
  int cpu;

  argument_integer(0, &cpu);
  return xv::routes::process_task_pin_cpu.from_lower(cpu);
}
#endif
uint64 sys_getuid() { return xv::routes::process_credentials_snapshot.from_lower().uid; }
uint64 sys_geteuid() { return xv::routes::process_credentials_snapshot.from_lower().effective_uid; }
uint64 sys_getgid() { return xv::routes::process_credentials_snapshot.from_lower().gid; }
uint64 sys_getegid() { return xv::routes::process_credentials_snapshot.from_lower().effective_gid; }
uint64 sys_setuid() { int value; argument_integer(0, &value); return xv::routes::process_credentials_set_uid.from_lower(value, false); }
uint64 sys_seteuid() { int value; argument_integer(0, &value); return xv::routes::process_credentials_set_uid.from_lower(value, true); }
uint64 sys_setgid() { int value; argument_integer(0, &value); return xv::routes::process_credentials_set_gid.from_lower(value, false); }
uint64 sys_setegid() { int value; argument_integer(0, &value); return xv::routes::process_credentials_set_gid.from_lower(value, true); }
uint64 sys_umask() { int mask; argument_integer(0, &mask); return xv::routes::process_credentials_set_mask.from_lower(mask); }
namespace
{
namespace flow = xv::flow;
struct GetGroupsFlow
{
  struct Context
  {
    int count;
    uint64 address;
    const xv::process_abi::CredentialState &state;
    uint64 result = static_cast<uint64>(-1);
  };
  static bool query(Context &c) noexcept { return c.count == 0; }
  static bool capacity(Context &c) noexcept
  {
    return c.count >= 0 && static_cast<unsigned>(c.count) >= c.state.group_count;
  }
  static bool copy(Context &c) noexcept
  {
    return !c.state.group_count ||
           xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), c.address, c.state.groups, c.state.group_count * sizeof(unsigned)) >= 0;
  }
  static void success(Context &c) noexcept { c.result = c.state.group_count; }
  struct Query;
  struct Capacity;
  struct Copy;
  struct Success;
  using Graph = flow::graph<
      Query,
      flow::types<flow::node<Query, flow::noop,
                             flow::branch<flow::condition<&query>, flow::go<Success>,
                                          flow::go<Capacity>>>,
                  flow::node<Capacity, flow::noop,
                             flow::branch<flow::condition<&capacity>, flow::go<Copy>,
                                          flow::stop>>,
                  flow::node<Copy, flow::noop,
                             flow::branch<flow::condition<&copy>, flow::go<Success>,
                                          flow::stop>>,
                  flow::node<Success, flow::action<&success>, flow::stop>>>;
};
struct SetGroupsFlow
{
  struct Context
  {
    int count;
    uint64 address;
    unsigned *groups;
    uint64 result = static_cast<uint64>(-1);
  };
  static bool capacity(Context &c) noexcept { return c.count >= 0 && c.count <= 16; }
  static bool copy(Context &c) noexcept
  {
    return !c.count || xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), c.groups, c.address, c.count * sizeof(unsigned)) >= 0;
  }
  static void apply(Context &c) noexcept
  {
    c.result = xv::routes::process_credentials_set_groups.from_lower(c.groups, c.count);
  }
  struct Capacity;
  struct Copy;
  struct Apply;
  using Graph = flow::graph<
      Capacity,
      flow::types<
          flow::node<
              Capacity, flow::noop,
              flow::branch<flow::condition<&capacity>, flow::go<Copy>, flow::stop>>,
          flow::node<Copy, flow::noop,
                     flow::branch<flow::condition<&copy>, flow::go<Apply>, flow::stop>>,
          flow::node<Apply, flow::action<&apply>, flow::stop>>>;
};

} // namespace

uint64 sys_getgroups()
{
  int count;
  uint64 address;
  argument_integer(0, &count);
  argument_address(1, &address);
  auto state = xv::routes::process_credentials_snapshot.from_lower();
  GetGroupsFlow::Context context{count, address, state};
  (void)GetGroupsFlow::Graph::run<0>(context);
  return context.result;
}
uint64 sys_setgroups()
{
  int count;
  uint64 address;
  argument_integer(0, &count);
  argument_address(1, &address);
  unsigned groups[16];
  SetGroupsFlow::Context context{count, address, groups};
  (void)SetGroupsFlow::Graph::run<0>(context);
  return context.result;
}
uint64 sys_clockticks()
{ uint64 value; asm volatile("rdtime %0" : "=r"(value)); return value; }

XV_BOOT_SYSCALL(getuid)
XV_BOOT_SYSCALL(geteuid)
XV_BOOT_SYSCALL(getgid)
XV_BOOT_SYSCALL(getegid)
XV_BOOT_SYSCALL(setuid)
XV_BOOT_SYSCALL(seteuid)
XV_BOOT_SYSCALL(setgid)
XV_BOOT_SYSCALL(setegid)
XV_BOOT_SYSCALL(getgroups)
XV_BOOT_SYSCALL(setgroups)
XV_BOOT_SYSCALL(umask)
XV_BOOT_SYSCALL(clockticks)
XV_BOOT_SYSCALL(sched_yield)
XV_BOOT_SYSCALL(fork)
XV_BOOT_SYSCALL(exit)
XV_BOOT_SYSCALL(wait, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(waitpid, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(sigaction)
XV_BOOT_SYSCALL(sigprocmask)
XV_BOOT_SYSCALL(sigpending)
XV_BOOT_SYSCALL(sigsuspend, RestartOnStop | ResumeSignalSuspend)
XV_BOOT_SYSCALL(sigreturn)
XV_BOOT_SYSCALL(kill)
XV_BOOT_SYSCALL(getpid)
XV_BOOT_SYSCALL(gettid)
XV_BOOT_SYSCALL(thread_word_timedwait)
XV_BOOT_SYSCALL(thread_word_wait)
XV_BOOT_SYSCALL(thread_signal)
XV_BOOT_SYSCALL(thread_word_wake)
XV_BOOT_SYSCALL(thread_create)
XV_BOOT_SYSCALL(thread_join)
XV_BOOT_SYSCALL(thread_exit)
XV_BOOT_SYSCALL(sbrk)
XV_BOOT_SYSCALL(pause, RestartOnStop)
XV_BOOT_SYSCALL(uptime)
XV_BOOT_SYSCALL(schedctl)
XV_BOOT_SYSCALL(getpgrp)
XV_BOOT_SYSCALL(setpgid)
XV_BOOT_SYSCALL(getsid)
XV_BOOT_SYSCALL(setsid)
XV_BOOT_SYSCALL(sigsend)
XV_BOOT_SYSCALL(sigdisposition)
#ifdef LAB_PGTBL
XV_BOOT_SYSCALL(vmprint)
XV_BOOT_SYSCALL(pgaccess)
#endif
#ifdef LAB_LOCK
XV_BOOT_SYSCALL(cpupin)
#endif
} // namespace xv::syscall
