module;
#include "kernel/io/cpu_hardware.h"

#include "kernel/core/arch/riscv/register_constants.h"

export module xv.arch;

export namespace xv::arch
{
#include "kernel/core/arch/riscv/register_operations.inc"
using ::xv::arch::CpuHardware;

// Capture machine-only CSRs before dropping to S-mode; publish online only
// after that hart completes its supervisor initialization.
void record_cpu_hardware(unsigned hart);
void mark_cpu_online(unsigned hart);
bool cpu_hardware(unsigned index,CpuHardware &result);
} // namespace xv::arch
