module xv.process:manager.wait.sleep;
import :arch;
import :lifecycle;
import :manager;

import :manager.wait;

namespace xv::process::internal
{
// Callers hold the condition lock while preparing, release it, then sleep.
void prepare_wait(void *channel, bool interruptible)
{
  wait_channels().prepare(*current(), channel, interruptible);
}

void sleep_current() { wait_channels().sleep(*current()); }

} // namespace xv::process::internal
