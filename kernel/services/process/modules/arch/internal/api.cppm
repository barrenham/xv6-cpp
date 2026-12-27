module;
#include "kernel/core/support/system_accounting.h"

module xv.process:arch;

import :arch.internal.registers;

namespace xv::process
{
class Process;

using xv::process::Context;
using xv::process::TrapFrame;

using CpuStatistics = xv::stats::Cpu;
using SystemStatistics = xv::stats::System;
bool cpu_statistics(unsigned cpu, CpuStatistics &result);
SystemStatistics system_statistics();
void account_timer(bool from_user);
void account_external_interrupt();
void account_dispatch();
void wire_execution_routes();

int cpu_id();
Process *current();      // null on an idle hart / before scheduling


void account_created();
void first_return();
void make_execution_runnable(Process &process);
void suspend_execution();
} // namespace xv::process
