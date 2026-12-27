module;
#include "kernel/services/process/boundary/signal.h"
#include "kernel/core/support/flow.h"

#include "kernel/core/support/types.h"
#include "kernel/core/arch/riscv/register_constants.h"

module xv.drivers;
import xv.memory_routes;
import xv.kernel_services;
import xv.routes;

import xv.arch;

import xv.sync;

import xv.print;

import xv.runtime;


import :platform;

namespace xv::drivers::detail
{
struct DeviceWaitFlow
{
  struct Context
  {
    void *channel;
    volatile unsigned short *index;
    unsigned short expected;
    unsigned long deadline;
    int result = 0;
  };

  static void attempt(Context &c) noexcept
  {
    // Recheck completion after subscribing. Each retry releases its channel
    // and timer registrations, then checks the same absolute deadline.
    xv::routes::ScopedPollWait wait;
    wait.watch(c.channel);
    wait.set_deadline(c.deadline);
    io_barrier();
    if (*c.index != c.expected)
    {
      c.result = 1;
    }
    else if (wait.failed() || xv::routes::process_task_is_killed.send() ||
             terminal_milliseconds() >= c.deadline)
    {
      c.result = -1;
    }
    else
    {
      wait.sleep();
    }
  }

  static bool finished(Context &c) noexcept
  {
    return c.result != 0;
  }
  struct Wait;
  using Graph =
      xv::flow::graph<Wait, xv::flow::types<xv::flow::node<
                                Wait, xv::flow::action<&attempt>,
                                xv::flow::branch<xv::flow::condition<&finished>,
                                                 xv::flow::stop, xv::flow::go<Wait>>>>>;
};

int wait_device_completion(void *channel, volatile unsigned short *index,
                           unsigned short expected, unsigned long deadline)
{
  if (!xv::routes::process_has_current_task.send())
  {
    return 0;
  }
  DeviceWaitFlow::Context context{channel, index, expected, deadline};
  (void)DeviceWaitFlow::Graph::run<0>(context);
  return context.result;
}

unsigned effective_uid()
{
  return xv::routes::process_credentials_snapshot.send().effective_uid;
}

unsigned effective_gid()
{
  return xv::routes::process_credentials_snapshot.send().effective_gid;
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

void *pin_controlling_terminal()
{
  return xv::routes::process_pin_controlling_terminal.send();
}

int claim_terminal(void *terminal)
{
  return xv::routes::process_claim_terminal.send(terminal);
}

int terminal_foreground(void *terminal)
{
  return xv::routes::process_terminal_foreground.send(terminal);
}

int set_terminal_foreground(void *terminal, int group)
{
  return xv::routes::process_set_terminal_foreground.send(terminal, group);
}

bool may_read_terminal(void *terminal)
{
  return xv::routes::process_may_read_terminal.send(terminal);
}

void post_terminal_interrupt(void *terminal, bool suspend)
{
  xv::routes::process_post_terminal_interrupt.send(terminal, suspend ? SIGTSTP : SIGINT);
}

bool process_killed()
{
  return xv::routes::process_task_is_killed.send();
}

void hangup_terminal(void *terminal)
{
  xv::routes::process_post_terminal_interrupt.send(terminal, SIGHUP);
  xv::routes::process_signals.send();
}

void detach_terminal(void *terminal)
{
  xv::routes::process_detach_terminal.send(terminal);
}

void service_terminal_signals()
{
  xv::routes::process_signals.send();
}

void free_terminal_page(void *page)
{
  xv::routes::memory_free_page.send(page, 0);
}

void dump_processes()
{
  xv::routes::process_dump.send();
}

unsigned long terminal_milliseconds()
{
  // QEMU virt's fixed 10 MHz timebase; independent of delayed software ticks.
  return xv::routes::timer_clock_ticks.send() / 10000;
}

int copy_in(void *destination, bool user, unsigned long source, unsigned count)
{
  return xv::routes::process_copy_in.send(destination, user, source, count);
}

int copy_out(bool user, unsigned long destination, void *source, unsigned count)
{
  return xv::routes::process_copy_out.send(user, destination, source, count);
}

void push_interrupts_off()
{
  xv::sync::push_interrupts_off();
}

void pop_interrupts_off()
{
  xv::sync::pop_interrupts_off();
}

bool panicking()
{
  return xv::print::panicking();
}

bool panicked()
{
  return xv::print::panicked();
}

void io_barrier()
{
  xv::arch::io_fence();
}

void *allocate_dma_page()
{
  return xv::routes::memory_allocate_page.send(0);
}

void free_dma_page(void *page)
{
  xv::routes::memory_free_page.send(page, 0);
}

void release_dma_page(void *page)
{
  xv::routes::memory_release_page.send(page);
}

unsigned long map_dma_pages(void *const *pages, unsigned count)
{
  auto *space = xv::routes::process_current_address_space_if_running.send();
  return space ? xv::routes::vm_map_device_pages.send(*space, pages, count) : 0;
}

bool mapped_dma_pages(void *const *pages, unsigned count)
{
  auto *space = xv::routes::process_current_address_space_if_running.send();
  return space && xv::routes::vm_device_mapping.send(*space, pages, count);
}

bool unmap_dma_pages()
{
  auto *space = xv::routes::process_current_address_space_if_running.send();
  return space && xv::routes::vm_unmap_device_pages.send(*space);
}

void zero_page(void *page)
{
  xv::runtime::fill(page, 0, PGSIZE);
}

[[noreturn]] void fail(const char *message)
{
  xv::print::panic(message);
}
} // namespace xv::drivers::detail
