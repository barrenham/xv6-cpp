module;
#include "kernel/lower/traps/modules/arch/riscv/entry.h"

module xv.trap;

import xv.kernel_services;
import xv.routes;
import :platform;


namespace xv::trap
{
void wire_service_routes()
{
  using namespace xv::routes;
  trap_arm_deadline.bind(arm_deadline_earlier);
  trap_take_stack_frame.bind(detail::take_stack_frame);
  trap_initialize_hart.bind(initialize_hart);
  trap_scheduler_stack_top.bind(scheduler_stack_top);
  trap_gateway_page.bind([] { return reinterpret_cast<unsigned long>(trampoline); });
  xv::routes::trap_return_to_user.bind(return_to_user);
  xv::routes::monotonic_milliseconds.bind(xv::trap::monotonic_milliseconds);
  xv::routes::arm_local_timer_earlier.bind(xv::trap::arm_local_timer_earlier);
  xv::routes::enable_local_interrupts.bind(xv::trap::enable_local_interrupts);
}
}
