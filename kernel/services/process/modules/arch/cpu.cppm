module;
#include "kernel/io/scheduler_task.h"

module xv.process:arch.internal.cpu;

import :arch;

namespace xv::process
{
// Per-hart architectural state. Interrupt nesting is accessed by the sync
// platform; current/context are managed by the scheduler with interrupts off.
struct CpuState
{
  Process *current = nullptr;
  Context context{};
};

CpuState *current_cpu();
CpuState *cpu_at(int index);
} // namespace xv::process

namespace xv::process::detail
{
void pin_scheduling_task(xv::scheduling::Task &task, int hart);
}
