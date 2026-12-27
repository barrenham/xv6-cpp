module xv.sync;

import xv.print;

import xv.kernel_services;
import xv.routes;

import :platform;

namespace xv::sync::detail
{
void push_interrupts_off()
{
  xv::sync::push_interrupts_off();
}

void pop_interrupts_off()
{
  xv::sync::pop_interrupts_off();
}

void *current_cpu()
{
  return xv::sync::hart_identity();
}

int current_pid()
{
  return xv::routes::process_running_thread_id.send();
}

bool interrupted()
{
  return xv::routes::process_interrupted.send();
}

void prepare_interruptible_sleep(void *channel)
{
  xv::routes::process_prepare_interruptible_sleep.send(channel);
}

void prepare_sleep(void *channel)
{
  xv::routes::process_prepare_sleep.send(channel);
}

void sleep_process()
{
  xv::routes::process_sleep.send();
}

void wake_processes(void *channel)
{
  xv::routes::process_wakeup.send(channel);
}

void wake_one_process(void *channel) { xv::routes::process_wakeup_one.send(channel); }

[[noreturn]] void fail(const char *message)
{
  xv::print::panic(message);
}
} // namespace xv::sync::detail
