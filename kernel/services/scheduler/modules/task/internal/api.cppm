module;
#include "kernel/io/scheduler_task.h"

export module xv.scheduler:task;

export namespace xv::scheduling
{
// Task storage is supplied by the memory service.
unsigned task_bytes();
unsigned task_alignment();
Task *construct_task(void *storage, Execution);
void destroy_task(Task &);
bool task_inactive(const Task &);
void set_task_affinity(Task &, int hart);
}
