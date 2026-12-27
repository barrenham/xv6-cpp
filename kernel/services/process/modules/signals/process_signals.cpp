module xv.process:signals.internal.process_signals;
import :manager;
import :lifecycle;

namespace xv::process
{
bool Process::is_killed() const { return internal::SignalOperations::is_killed(*this); }
void Process::request_kill() { internal::SignalOperations::request_kill(*this); }
int Process::termination_status(int *selected) const
{
  return internal::SignalOperations::termination_status(*this, selected);
}
} // namespace xv::process
