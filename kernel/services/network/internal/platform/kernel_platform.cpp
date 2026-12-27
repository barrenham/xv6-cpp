module;
#include "kernel/routing/boundary/upper/kernel_work.h"

module xv.net;
import xv.memory_routes;
import xv.kernel_services;
import :platform;
import xv.routes;
import xv.print;

namespace
{
unsigned long timer_generation = 1;
}

namespace xv::net::detail
{
[[noreturn]] void fail(const char *message)
{
  xv::print::panic(message);
}

void *allocate_page()
{
  return xv::routes::memory_allocate_page.send(0);
}

void free_page(void *page)
{
  xv::routes::memory_free_page.send(page, 0);
}

unsigned long milliseconds()
{
  return xv::routes::monotonic_milliseconds.send();
}

bool interrupted()
{
  return xv::routes::process_interrupted.send();
}

int copy_in(void *destination, unsigned long source, unsigned count)
{
  return xv::routes::process_copy_in.send(destination, true, source, count);
}

int copy_out(unsigned long destination, const void *source, unsigned count)
{
  return xv::routes::process_copy_out.send(true, destination, source, count);
}

void prepare_sleep(void *channel)
{
  xv::routes::process_prepare_interruptible_sleep.send(channel);
}

void sleep()
{
  xv::routes::process_sleep.send();
}

void sleep_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline)
{
  xv::routes::process_wait_locked_until.send(channel, lock, deadline);
}

void timers_changed()
{
  __atomic_add_fetch(&timer_generation, 1UL, __ATOMIC_RELEASE);
  xv::routes::process_wakeup.send(&timer_generation);
  // A local one-shot kick also wakes an idle hart and provides a scheduling
  // opportunity after RX interrupts. No remote CSR write or periodic 1 kHz tick.
  xv::routes::arm_local_timer_earlier.send(1);
}

void wake(void *channel)
{
  xv::routes::process_wakeup.send(channel);
}
} // namespace xv::net::detail

namespace xv::net
{
namespace
{
void timer_worker()
{
  xv::routes::enable_local_interrupts.send();
  unsigned passes = 0;
  for (;;)
  {
    auto generation = __atomic_load_n(&timer_generation, __ATOMIC_ACQUIRE);
    timer_tick();
    auto next = next_timer_deadline();
    if (++passes == 8)
    {
      passes = 0;
      xv::routes::process_yield.send();
    }
    xv::routes::process_wait_for_generation.send(timer_generation, generation, next);
  }
}
} // namespace

void wire_timer_worker() { xv::routes::net_run_timers.bind(timer_worker); }

void start_timer_worker()
{
  xv::routes::process_create_kernel_task.send("net-timers", xv::routes::KernelWork::NetworkTimers);
}
} // namespace xv::net
