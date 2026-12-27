module xv.scheduler;
import xv.routes;
import :platform;
import xv.print;

namespace xv::scheduler::detail
{
unsigned long scheduling_time() { return xv::routes::timer_clock_ticks.send(); }
[[noreturn]] void queue_fail(const char *message) { xv::print::panic(message); }
}
