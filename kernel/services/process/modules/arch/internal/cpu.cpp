module;
#include "kernel/core/support/param.h"
#include "kernel/core/support/system_accounting.h"

module xv.process:arch.internal.cpu_runtime;

import :arch;
import :arch.internal.cpu;
import xv.arch;
import xv.sync;

namespace xv::process
{
namespace
{
constinit CpuState cpus[NCPU]{};
constinit xv::stats::Accounting<NCPU> accounting;
} // namespace

bool cpu_statistics(unsigned cpu, CpuStatistics &result)
{
  return accounting.cpu(cpu, result);
}

SystemStatistics system_statistics()
{
  return accounting.system();
}

void account_timer(bool user)
{
  accounting.timer(cpu_id(), user, current_cpu()->current != nullptr);
}

void account_external_interrupt()
{
  accounting.external(cpu_id());
}

void account_dispatch()
{
  accounting.dispatch();
}

void account_created()
{
  accounting.created();
}

// CPU identity/current_cpu require interrupts off; current() brackets its lookup.
int cpu_id()
{
  int id = xv::arch::r_tp();
  return id;
}

CpuState *current_cpu(void)
{
  int id = cpu_id();
  CpuState *c = &cpus[id];
  return c;
}

Process *current(void)
{
  xv::sync::push_interrupts_off();
  CpuState *c = current_cpu();
  Process *p = c->current;
  xv::sync::pop_interrupts_off();
  return p;
}

CpuState *cpu_at(int index)
{
  return &cpus[index];
}

} // namespace xv::process
