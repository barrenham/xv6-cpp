module;
extern "C" int xv_test_timer_hart_id();
extern "C" unsigned long xv_test_timer_time();
extern "C" void xv_test_timer_arm_timer(unsigned long);
extern "C" bool xv_test_timer_interrupted();
extern "C" void xv_test_timer_prepare_interruptible_sleep(void *);
extern "C" void xv_test_timer_sleep();
extern "C" void xv_test_timer_wakeup(void *);

module xv.timer;

import :platform;

namespace xv::timer::detail
{
int hart_id() { return xv_test_timer_hart_id(); }
unsigned long time() { return xv_test_timer_time(); }
void arm_timer(unsigned long deadline) { xv_test_timer_arm_timer(deadline); }
bool interrupted() { return xv_test_timer_interrupted(); }
void prepare_interruptible_sleep(void *channel) { xv_test_timer_prepare_interruptible_sleep(channel); }
void sleep() { xv_test_timer_sleep(); }
void wakeup(void *channel) { xv_test_timer_wakeup(channel); }
}
