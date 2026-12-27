module;
#include "kernel/io/scheduler_task.h"

module xv.process:manager.storage.kernel_platform;

import :manager.storage.platform;
import xv.memory_routes;
import xv.routes;
import xv.arch;
import xv.print;

namespace xv::process::detail
{
xv::scheduling::Task *create_scheduling_task(xv::scheduling::Execution execution)
{
  return xv::routes::scheduler_create_task.send(execution);
}

void destroy_scheduling_task(xv::scheduling::Task &task)
{
  xv::routes::scheduler_destroy_task.send(task);
}

bool scheduling_task_retirable(const xv::scheduling::Task &task)
{
  return xv::routes::scheduler_task_retirable.send(task);
}

// A bucket/timer lock pins a foreign stack object, but does not invalidate a
// cached translation from an earlier owner of the same recyclable stack VA.
// Scheduler fences protect dispatch, not an idle hart following such pointers.
void synchronize_kernel_mappings()
{
  xv::arch::sfence_vma();
}

void arm_deadline_timer(unsigned long milliseconds)
{
  if (milliseconds == ~0UL)
  {
    return;
  }
  auto now = xv::routes::timer_clock_ticks.send();
  auto deadline = milliseconds > (~0UL / 10000) ? ~0UL : milliseconds * 10000;
  // One millisecond minimum spacing prevents an already-due queue from causing
  // an interrupt storm. The registering hart arms itself, also on SMP.
  if (deadline < now + 10000)
  {
    deadline = now + 10000;
  }
  xv::routes::trap_arm_deadline.send(deadline);
}

void initialize_process_objects(unsigned long bytes, unsigned long alignment)
{
  xv::routes::memory_initialize_process_objects.send(bytes, alignment);
}
void *allocate_process_object() { return xv::routes::memory_allocate_process_object.send(); }
void free_process_object(void *object) { xv::routes::memory_free_process_object.send(object); }
void *allocate_process_page() { return xv::routes::memory_allocate_page.send(0); }
void free_process_page(void *page) { xv::routes::memory_free_page.send(page, 0); }
unsigned long allocate_kernel_stack() { return xv::routes::memory_allocate_stack.send(); }
void free_kernel_stack(unsigned long address) { xv::routes::memory_free_stack.send(address); }

[[noreturn]] void storage_fail(const char *message)
{
  xv::print::panic(message);
}
} // namespace xv::process::detail
