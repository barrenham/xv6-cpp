module xv.net:platform;
import xv.sync;

namespace xv::net::detail
{
void *allocate_page();
void free_page(void *page);
[[noreturn]] void fail(const char *message);
unsigned long milliseconds();
bool interrupted();
int copy_in(void *destination, unsigned long source, unsigned count);
int copy_out(unsigned long destination, const void *source, unsigned count);
void prepare_sleep(void *channel);
void sleep();
void sleep_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline);
void wake(void *channel);
void timers_changed();

struct TimerChange
{
  ~TimerChange()
  {
    timers_changed();
  }
};
} // namespace xv::net::detail
