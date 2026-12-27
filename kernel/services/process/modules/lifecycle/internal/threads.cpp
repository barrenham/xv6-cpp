module xv.process:lifecycle.internal.threads;

import :lifecycle;
import :manager;

namespace xv::process
{
void
Process::request_group_exit(int status, int signal) {
  if (!ThreadStateManager::of(*this).resources_ || !__atomic_load_n(&ThreadStateManager::of(*this).resources_->threaded, __ATOMIC_ACQUIRE))
  {
    return;
  }
  unsigned long expected = 0;
  auto value = (static_cast<unsigned long>(static_cast<unsigned>(status)) << 16) |
               (static_cast<unsigned long>(signal & 127) << 1) | 1UL;
  (void)__atomic_compare_exchange_n(&ThreadStateManager::of(*this).resources_->exit_request, &expected, value, false,
                                    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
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
