module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/services/scheduler/internal/task.h"

module xv.scheduler;

namespace xv::scheduling
{
unsigned task_bytes() { return sizeof(Task); }
unsigned task_alignment() { return alignof(Task); }

Task *construct_task(void *storage, Execution owner)
{
  return new (storage) Task(owner);
}

void destroy_task(Task &task) { task.~Task(); }

bool task_inactive(const Task &task)
{
  return !task.queued && !task.entity.queued && !task.entity.running;
}

void set_task_affinity(Task &task, int hart)
{
  __atomic_store_n(&task.hart, hart, __ATOMIC_RELEASE);
}
}
