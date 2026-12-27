module xv.timer;

import xv.routes;
import :platform;

namespace xv::timer
{
namespace
{
constinit TickClock system_clock;
}

void initialize() { system_clock.initialize(); }

void wire_routes()
{
  xv::routes::timer_initialize.bind(initialize);
  xv::routes::timer_clock_ticks.bind(detail::time);
  xv::routes::timer_arm_hart.bind([] { detail::arm_timer(detail::time() + TimerInterval); });
  xv::routes::timer_interrupt.bind([] { return system_clock.interrupt(); });
  xv::routes::timer_pause.bind([](int count) { return system_clock.pause(count); });
  xv::routes::timer_uptime.bind([] { return system_clock.uptime(); });
}
}
