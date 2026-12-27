module xv.timer;

import :platform;
import xv.arch;
import xv.kernel_services;
import xv.routes;

namespace xv::timer::detail
{
int hart_id() { return xv::routes::process_cpu_id.send(); }
unsigned long time() { return xv::arch::r_time(); }
void arm_timer(unsigned long deadline) { xv::arch::w_stimecmp(deadline); }
bool interrupted() { return xv::routes::process_interrupted.send(); }
void prepare_interruptible_sleep(void *channel)
{
  xv::routes::process_prepare_interruptible_sleep.send(channel);
}
void sleep() { xv::routes::process_sleep.send(); }
void wakeup(void *channel) { xv::routes::process_wakeup.send(channel); }
}
