module;
#include "kernel/io/scheduler_task.h"

export module xv.scheduler;
export import :task;

#ifdef XV_SCHEDULER_CONTRACT_TEST
export import :queues_api;
#endif

export namespace xv::scheduler
{
void wire_routes();
void initialize();
}
