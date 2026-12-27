module;
#include "kernel/services/process/boundary/signal.h"

module xv.process:signals.internal.process_signals;
import :manager;
import :lifecycle;
import :signals;

namespace xv::process
{
bool Process::is_killed() const
{
  xv::sync::ScopedLock guard(lock);
  if (SignalStateManager::of(*this).pending_signals_.caught_signal()) SignalStateManager::of(*this).syscall_interrupted_ = true;
  return SignalStateManager::of(*this).killed != 0 || exec_stopped() || group_exit_requested() ||
         SignalStateManager::of(*this).pending_signals_.interrupting();
}

void Process::request_kill()
{
  xv::sync::ScopedLock guard(lock);
  SignalStateManager::of(*this).killed = 1;
}

int
Process::termination_status(int *selected) const {
  xv::sync::ScopedLock guard(lock);
  auto request =
      ThreadStateManager::of(*this).resources_ ? __atomic_load_n(&ThreadStateManager::of(*this).resources_->exit_request, __ATOMIC_ACQUIRE) : 0;
  if (request)
  {
    if (selected)
    {
      *selected = (request >> 1) & 127;
    }
    return static_cast<int>(static_cast<unsigned>(request >> 16));
  }
  int signal = SignalStateManager::of(*this).pending_signals_.terminating_signal();
  if (selected)
  {
    *selected = signal;
  }
  return signal ? SIGNAL_EXIT_STATUS(signal) : (SignalStateManager::of(*this).killed ? -1 : 0);
}
} // namespace xv::process
