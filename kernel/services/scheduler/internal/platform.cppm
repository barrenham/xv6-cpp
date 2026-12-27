module xv.scheduler:platform;

namespace xv::scheduler::detail
{
unsigned long scheduling_time();
[[noreturn]] void queue_fail(const char *);
}
