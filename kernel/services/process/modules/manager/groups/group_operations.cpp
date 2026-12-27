module;
#include "kernel/services/process/boundary/signal.h"

module xv.process:manager.groups.group_operations;
import :manager.records;
import :manager;
import :signals;
import :manager.groups.membership;
import :arch;
import :lifecycle;
import :manager.internal.coordinator;
import xv.routes;

namespace xv::process
{
int ProcessManager::get_process_group()
{
  return groups_.get_group(MembershipManager::of(current()->group_leader()));
}

int ProcessManager::set_process_group(int pid, int group)
{
  return groups_.set_group(MembershipManager::of(current()->group_leader()), pid, group);
}

int ProcessManager::get_session(int pid)
{
  return groups_.get_session(MembershipManager::of(current()->group_leader()), pid);
}

int ProcessManager::create_session()
{
  return groups_.create_session(MembershipManager::of(current()->group_leader()));
}

void ProcessManager::did_exec(Process &process)
{
  groups_.did_exec(MembershipManager::of(process.group_leader()));
}

void ProcessManager::detach_terminal(void *terminal)
{
  groups_.detach_terminal(terminal);
}

void *
ProcessManager::pin_controlling_terminal() {
  return groups_.pin_terminal(MembershipManager::of(current()->group_leader()), [](void *terminal) {
    return xv::routes::drivers_pin_terminal.send(terminal);
  });
}

int ProcessManager::claim_terminal(void *terminal)
{
  return groups_.claim_terminal(MembershipManager::of(current()->group_leader()), terminal);
}

int ProcessManager::terminal_foreground(void *terminal)
{
  return groups_.foreground(MembershipManager::of(current()->group_leader()), terminal);
}

int ProcessManager::set_terminal_foreground(void *terminal, int group)
{
  return groups_.set_foreground(MembershipManager::of(current()->group_leader()), terminal, group);
}

bool ProcessManager::may_read_terminal(void *terminal)
{
  auto *process = current();
  if (groups_.may_read_terminal(MembershipManager::of(process->group_leader()), terminal))
  {
    return true;
  }
  SignalStateManager::of(*process).pending_signals_.post_process(SIGTTIN);
  return false;
}
} // namespace xv::process
