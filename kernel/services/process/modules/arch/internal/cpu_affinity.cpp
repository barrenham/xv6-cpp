module;
#include "kernel/core/support/param.h"

module xv.process:arch.internal.cpu_affinity;
import :manager;
import :arch;
import :lifecycle;
import :arch.internal.cpu;
import xv.sync;

namespace xv::process
{
int Process::pin_cpu(int index)
{
  if (index < 0 || index >= NCPU)
  {
    return -1;
  }
  xv::sync::ScopedLock guard(lock);
  detail::pin_scheduling_task(*ExecutionStateManager::of(*this).scheduling_task_, index);
  return 0;
}

} // namespace xv::process
