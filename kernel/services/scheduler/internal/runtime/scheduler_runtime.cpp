module;
#include "kernel/services/scheduler/internal/task.h"

module xv.scheduler;

import :scheduler_runtime;
import xv.arch;
import xv.kernel_services;
import xv.routes;
import xv.memory_routes;
import xv.print;

namespace xv::scheduler
{
void SchedulerRuntime::run()
{
  const int hart = xv::routes::process_cpu_id.send();
  for (;;)
  {
    // Service pending IRQs, then close the empty-queue-to-WFI window.
    xv::arch::intr_on();
    xv::arch::intr_off();
    if (auto *task = ready_->take(hart))
    {
      __atomic_fetch_add(&task->references, 1U, __ATOMIC_RELAXED);
      __atomic_store_n(&task->dispatching, true, __ATOMIC_RELEASE);
      ready_->start(*task);
      xv::routes::process_execution_dispatch.send(task->execution);
      ready_->stop(*task);
      __atomic_store_n(&task->dispatching, false, __ATOMIC_RELEASE);
      release_task_reference(*task);
      xv::routes::process_signals.send();
      continue;
    }
#ifndef LAB_FS
    asm volatile("wfi");
#endif
  }
}

void release_task_reference(xv::scheduling::Task &task)
{
  if (__atomic_sub_fetch(&task.references, 1U, __ATOMIC_ACQ_REL))
    return;
  xv::scheduling::destroy_task(task);
  if (!xv::routes::memory_free_object.send(&task))
    xv::print::panic("scheduler: failed to free task");
}

void SchedulerRuntime::make_runnable(xv::scheduling::Task &task, bool waking)
{
  ready_->enqueue(task);
  if (waking)
    ++wake_epoch_[xv::routes::process_cpu_id.send()];
}

bool SchedulerRuntime::timer_tick()
{
  auto *task = xv::routes::process_current_task.send();
  return task && ready_->tick(*task, xv::routes::process_cpu_id.send());
}

unsigned long SchedulerRuntime::wake_epoch() const
{
  return wake_epoch_[xv::routes::process_cpu_id.send()];
}
} // namespace xv::scheduler
