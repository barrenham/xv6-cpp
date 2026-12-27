module xv.process:signals.internal.user_signals;
import :lifecycle;
import :manager;

namespace xv::process
{
int Process::signal_action(int signal, unsigned long address, unsigned long old, unsigned long restorer)
{
  return internal::SignalOperations::action(*this, signal, address, old, restorer);
}

int Process::signal_mask(int how, unsigned long address, unsigned long old)
{
  return internal::SignalOperations::mask(*this, how, address, old);
}

int Process::signal_pending(unsigned long address)
{
  return internal::SignalOperations::pending(*this, address);
}

int Process::signal_suspend(unsigned long address)
{
  return internal::SignalOperations::suspend(*this, address);
}

bool Process::enter_signal_handler()
{
  return internal::SignalOperations::enter_handler(*this);
}

unsigned long Process::signal_return()
{
  return internal::SignalOperations::return_from_handler(*this);
}

void Process::begin_system_call()
{
  internal::SignalOperations::begin_system_call(*this);
}

long Process::finish_system_call(unsigned flags, unsigned long argument, long result)
{
  return internal::SignalOperations::finish_system_call(*this, flags, argument, result);
}

} // namespace xv::process
