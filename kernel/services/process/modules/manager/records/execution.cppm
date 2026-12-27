module;
#include "kernel/io/scheduler_task.h"
#include "kernel/routing/boundary/upper/kernel_work.h"

module xv.process:manager.records.execution;

import :arch;
import :manager.records.bindings;

namespace xv::process
{
struct ExecutionStateRecord
{
  unsigned long kstack = 0;
  TrapFrame *trapframe = nullptr;
  Context context{};
  unsigned long cpu_ticks_ = 0, cpu_started_ = 0;
  xv::scheduling::Task *scheduling_task_ = nullptr;
  xv::routes::KernelWork kernel_work_{};
};
using ExecutionStateManager = TaskRecordManager<ExecutionStateRecord, TaskRecordSlot::Execution>;
}
