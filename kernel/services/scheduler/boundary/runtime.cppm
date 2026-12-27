module;
#include "kernel/io/scheduler_task.h"

export module xv.scheduler;

#ifdef XV_SCHEDULER_CONTRACT_TEST
export import :ready_queue;
export import :fifo_queue;
export import :policy_queue;
#endif

export namespace xv::scheduler
{
void wire_routes();
void initialize();
}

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
