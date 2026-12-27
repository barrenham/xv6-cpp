module;
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/io/scheduler_task.h"
#include "kernel/services/process/boundary/execution.h"

module xv.process:arch.internal.execution;
import :arch.internal.registers;
import :manager;
import :arch;
import :arch.internal.cpu;
import :lifecycle;

import xv.arch;
import xv.kernel_services;
import xv.memory_routes;
import xv.print;
import xv.routes;
import xv.sync;

namespace xv::process
{
class ExecutionService
{
  using Execution = xv::scheduling::Execution;
  using Task = xv::scheduling::Task;

  static Process &resolve(Execution execution)
  {
    return *static_cast<Process *>(execution.token);
  }

public:
  static Task *current_task()
  {
    auto *process = current();
    return process ? process->scheduling_task() : nullptr;
  }

  static void ready(Process &process)
  {
    if (!process.lock.holding() || process.state == ProcessState::Unused ||
        process.state == ProcessState::Zombie || process.state == ProcessState::ThreadZombie ||
        process.state == ProcessState::Runnable)
      xv::print::panic("scheduler: invalid runnable transition");

    const bool waking = process.state == ProcessState::Sleeping;
    process.state = ProcessState::Runnable;
    xv::routes::scheduler_runnable.send(*process.scheduling_task(), waking);
  }

  static void dispatch(Execution execution)
  {
    auto &process = resolve(execution);
    process.lock.acquire();
    if (process.state != ProcessState::Runnable)
      xv::print::panic("scheduler: queued process is not runnable");
    auto &cpu = *current_cpu();
    process.state = ProcessState::Running;
    ExecutionStateManager::of(process).cpu_started_ = xv::routes::timer_clock_ticks.send();
    cpu.current = &process;
    account_dispatch();

    // Stack virtual addresses may be recycled across dispatches.
    xv::arch::sfence_vma();
    xv::routes::drivers_synchronize_code.send();
    swtch(&cpu.context, &ExecutionStateManager::of(process).context);
    xv::arch::sfence_vma();

    xv::sync::set_interrupt_restore_enabled(false);
    ExecutionStateManager::of(process).cpu_ticks_ += xv::routes::timer_clock_ticks.send() - ExecutionStateManager::of(process).cpu_started_;
    ExecutionStateManager::of(process).cpu_started_ = 0;
    cpu.current = nullptr;
    process.lock.release();
  }

  static void yield()
  {
    auto &process = *current();
    process.lock.acquire();
    ready(process);
    suspend();
    process.lock.release();
  }

  static void suspend()
  {
    auto &process = *current();
    if (!process.lock.holding() || xv::sync::interrupt_depth() != 1 ||
        process.state == ProcessState::Running || xv::arch::intr_get())
      xv::print::panic("sched: invalid execution state at suspend");
    const bool restore_enabled = xv::sync::interrupt_restore_enabled();
    // Live wait records remain above SP while the process is suspended.
    xv::routes::memory_trim_stack.send(process.kernel_stack(), xv::arch::r_sp() - PGSIZE);
    swtch(&ExecutionStateManager::of(process).context, &current_cpu()->context);
    // The process can resume on another hart.
    xv::sync::set_interrupt_restore_enabled(restore_enabled);
  }
};

void make_execution_runnable(Process &process) { ExecutionService::ready(process); }
void suspend_execution() { ExecutionService::suspend(); }

void detail::pin_scheduling_task(xv::scheduling::Task &task, int hart)
{
  xv::routes::scheduler_pin_task.send(task, hart);
}

void wire_execution_routes()
{
  using namespace xv::routes;
  process_current_task.bind(ExecutionService::current_task);
  process_execution_dispatch.bind(ExecutionService::dispatch);
  process_yield.bind(ExecutionService::yield);

  process_syscall_arguments.bind([] {
    const auto &frame = *current()->registers();
    return SystemCallArguments{frame.a7, {frame.a0, frame.a1, frame.a2, frame.a3, frame.a4, frame.a5}};
  });
  process_syscall_result.bind([](unsigned long value) { current()->registers()->a0 = value; });
  process_restart_syscall.bind([](unsigned long argument) {
    auto &frame = *current()->registers();
    frame.epc -= 4;
    frame.a0 = argument;
  });
  process_set_user_pc.bind([](unsigned long pc) { current()->registers()->epc = pc; });
  process_advance_user_pc.bind([](unsigned long bytes) { current()->registers()->epc += bytes; });
  process_prepare_user_return.bind([](const UserReturnContext &context) {
    auto &frame = *current()->registers();
    frame.kernel_satp = context.kernel_page_table;
    frame.kernel_sp = context.kernel_stack_top;
    frame.kernel_trap = context.trap_entry;
    frame.kernel_hartid = context.hart;
    return frame.epc;
  });
}
} // namespace xv::process
