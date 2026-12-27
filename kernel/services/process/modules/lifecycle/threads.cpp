module xv.process:lifecycle.internal.threads;

import :lifecycle;
import :manager;

namespace xv::process
{
void
Process::request_group_exit(int status, int signal) {
  internal::request_group_exit(*this, status, signal);
}

bool
Process::prepare_exec() {
  return internal::prepare_exec.send();
}

void
Process::finish_exec() {
  internal::finish_exec.send();
}
} // namespace xv::process
