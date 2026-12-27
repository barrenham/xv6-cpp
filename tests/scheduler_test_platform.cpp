module;
#include <cstdlib>

module xv.scheduler;

import :platform;

namespace xv::scheduler::detail
{
unsigned long scheduling_time() { return 0; }

[[noreturn]] void queue_fail(const char *)
{
  std::_Exit(99);
}
}
