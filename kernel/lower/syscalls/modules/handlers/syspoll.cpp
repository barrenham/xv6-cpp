module;
#include "kernel/io/filesystem_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/core/support/flow.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/core/support/param.h"
#include "kernel/io/posix_errno.h"

export module xv.syscall.poll;
import xv.memory_routes;
import xv.routes;
import xv.kernel_services;
import xv.sync;
import xv.syscall.arguments;

namespace xv::syscall
{
namespace
{
namespace flow = xv::flow;

struct PollFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    pollfd *descriptors;
    xv::fs::File **files;
    int count, timeout;
    unsigned long address, start;
    xv::routes::ScopedPollWait<true> &wait;
    bool registering;
    xv::sync::PollTable *table;
    int ready = 0;
    unsigned long result = static_cast<unsigned long>(-1);
  };

  static void scan(Context &c) noexcept
  {
    c.ready = 0;
    for (int i = 0; i < c.count; ++i)
    {
      auto &descriptor = c.descriptors[i];
      descriptor.revents = 0;
      if (descriptor.fd < 0)
      {
        continue;
      }
      if (c.table)
      {
        c.table->request(static_cast<unsigned short>(descriptor.events) | POLLERR |
                         POLLHUP | POLLNVAL);
      }
      auto *file = c.files[i];
      unsigned events =
          file ? xv::routes::fs_file_poll.from_lower(file, c.registering ? c.table : nullptr)
               : POLLNVAL;
      descriptor.revents = events & (static_cast<unsigned short>(descriptor.events) |
                                     POLLERR | POLLHUP | POLLNVAL);
      if (descriptor.revents)
      {
        ++c.ready;
      }
    }
  }

  static bool complete(Context &c) noexcept
  {
    return c.ready || c.timeout == 0 ||
           (c.timeout > 0 && xv::routes::timer_clock_ticks.from_lower() - c.start >=
                                 static_cast<unsigned long>(c.timeout) * 10000);
  }

  static bool copy_results(Context &c) noexcept
  {
    return !c.count || xv::routes::vm_copy_out.from_lower(c.memory, c.address, c.descriptors,
                                                   c.count * sizeof(pollfd)) >= 0;
  }

  static void success(Context &c) noexcept
  {
    c.result = c.ready;
  }

  static bool killed(Context &) noexcept
  {
    return xv::routes::process_interrupted.from_lower();
  }

  static bool failed(Context &c) noexcept
  {
    return c.wait.failed();
  }

  static void
  no_memory(Context &c) noexcept {
    c.result = -ENOMEM;
  }

  static void
  fault(Context &c) noexcept {
    c.result = -EFAULT;
  }

  static void
  interrupted(Context &c) noexcept {
    c.result = -EINTR;
  }

  static void sleep(Context &c) noexcept
  {
    c.registering = false;
    c.wait.sleep();
  }
  struct Scan;
  struct CopyResults;
  struct Success;
  struct Killed;
  struct Failed;
  struct Sleep;
  struct NoMemory;
  struct Fault;
  struct Interrupted;
  using Graph = flow::graph<
      Scan,
      flow::types<flow::node<Scan, flow::action<&scan>,
                             flow::branch<flow::condition<&complete>,
                                          flow::go<CopyResults>, flow::go<Killed>>>,
                  flow::node<CopyResults, flow::noop,
                             flow::branch<flow::condition<&copy_results>,
                                          flow::go<Success>, flow::go<Fault>>>,
                  flow::node<Success, flow::action<&success>, flow::stop>,
                  flow::node<Killed, flow::noop,
                             flow::branch<flow::condition<&killed>,
                                          flow::go<Interrupted>, flow::go<Failed>>>,
                  flow::node<Failed, flow::noop,
                             flow::branch<flow::condition<&failed>, flow::go<NoMemory>,
                                          flow::go<Sleep>>>,
                  flow::node<NoMemory, flow::action<&no_memory>, flow::stop>,
                  flow::node<Fault, flow::action<&fault>, flow::stop>,
                  flow::node<Interrupted, flow::action<&interrupted>, flow::stop>,
                  flow::node<Sleep, flow::action<&sleep>, flow::go<Scan>>>>;
};
} // namespace

unsigned long sys_poll()
{
  unsigned long address;
  int count, timeout;
  argument_address(0, &address);
  argument_integer(1, &count);
  argument_integer(2, &timeout);
  if (count < 0 || count > NOFILE)
  {
    return -EINVAL;
  }
  pollfd descriptors[NOFILE];
  auto &memory = xv::routes::process_memory_from_lower();
  if (count &&
      xv::routes::vm_copy_in.from_lower(memory, descriptors, address, count * sizeof(pollfd)) < 0)
  {
    return -EFAULT;
  }

  struct HeldFiles
  {
    xv::fs::File *entries[NOFILE]{};

    ~HeldFiles()
    {
      for (auto *file : entries)
      {
        if (file)
        {
          xv::routes::fs_file_release.from_lower(file);
        }
      }
    }
  } held;

  for (int i = 0; i < count; ++i)
  {
    held.entries[i] = xv::routes::fs_retain_fd.from_lower(xv::routes::process_file_context.from_lower(), descriptors[i].fd);
  }
  xv::routes::ScopedPollWait<true> wait;
  const auto start = xv::routes::timer_clock_ticks.from_lower();
  if (timeout > 0)
  {
    wait.set_deadline(start / 10000 + static_cast<unsigned>(timeout) +
                      (start % 10000 != 0));
  }
  bool registering = timeout != 0;
  auto *table = registering && count ? wait.table() : nullptr;
  PollFlow::Context context{memory, descriptors, held.entries, count,       timeout,
                            address,  start,       wait,         registering, table};
  (void)PollFlow::Graph::run<0>(context);
  return context.result;
}

XV_BOOT_SYSCALL(poll)
} // namespace xv::syscall
