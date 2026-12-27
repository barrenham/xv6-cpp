module xv.timer:platform;

namespace xv::timer::detail
{
int hart_id();
unsigned long time();
void arm_timer(unsigned long deadline);
bool interrupted();
void prepare_interruptible_sleep(void *channel);
void sleep();
void wakeup(void *channel);
}
