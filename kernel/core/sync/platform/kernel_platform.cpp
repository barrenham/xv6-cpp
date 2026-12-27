module;

#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/support/param.h"

module xv.sync;

import xv.arch;
import xv.print;

namespace xv::sync
{
namespace
{
struct HartInterrupts
{
  unsigned depth = 0;
  bool restore_enabled = false;
};

constinit HartInterrupts hart_interrupts[NCPU];

HartInterrupts &interrupts() { return hart_interrupts[xv::arch::r_tp()]; }
}

void push_interrupts_off()
{
  // Disable preemption before looking up the hart-local state.
  const bool enabled = (xv::arch::rc_sstatus(SSTATUS_SIE) & SSTATUS_SIE) != 0;
  auto &state = interrupts();
  if (!state.depth++)
    state.restore_enabled = enabled;
}

void pop_interrupts_off()
{
  auto &state = interrupts();
  if (xv::arch::intr_get())
    xv::print::panic("pop_off - interruptible");
  if (!state.depth)
    xv::print::panic("pop_off");
  if (!--state.depth && state.restore_enabled)
    xv::arch::intr_on();
}

unsigned interrupt_depth() { return interrupts().depth; }
bool interrupt_restore_enabled() { return interrupts().restore_enabled; }
void set_interrupt_restore_enabled(bool enabled) { interrupts().restore_enabled = enabled; }
void *hart_identity() { return &interrupts(); }
} // namespace xv::sync
