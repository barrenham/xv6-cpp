module;
#include "kernel/io/filesystem_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/syscalls/boundary/boot_plugin.h"
#include "kernel/core/support/flow.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/core/support/placement_new.hpp"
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

struct PollBatch
{
  static constexpr int Capacity = 32;
  PollBatch *next = nullptr;
  int count = 0;
  pollfd descriptors[Capacity];
  xv::fs::File *files[Capacity]{};
};

struct PollBatches
{
  PollBatch first;

  ~PollBatches()
  {
    auto *batch = &first;
    while (batch)
    {
      for (int i = 0; i < batch->count; ++i)
        if (batch->files[i])
          xv::routes::fs_file_release.send(batch->files[i]);
      auto *next = batch->next;
      if (batch != &first)
      {
        batch->~PollBatch();
        xv::routes::memory_free_object.send(batch);
      }
      batch = next;
    }
  }

  int load(xv::memory::AddressSpace &memory, unsigned long address, int count)
  {
    auto *batch = &first;
    while (count)
    {
      batch->count = count < PollBatch::Capacity ? count : PollBatch::Capacity;
      const unsigned bytes = batch->count * sizeof(pollfd);
      if (xv::routes::vm_copy_in.send(memory, batch->descriptors, address, bytes) < 0)
        return -EFAULT;
      count -= batch->count;
      address += bytes;
      if (count)
      {
        auto *storage = xv::routes::memory_allocate_object.send(sizeof(PollBatch), alignof(PollBatch));
        if (!storage)
          return -ENOMEM;
        batch->next = new (storage) PollBatch{};
        batch = batch->next;
      }
    }
    if (!first.count)
      return 0;
    auto &context = xv::routes::process_file_context.send();
    for (batch = &first; batch; batch = batch->next)
      for (int i = 0; i < batch->count; ++i)
        if (batch->descriptors[i].fd >= 0)
          batch->files[i] = xv::routes::fs_retain_fd.send(context, batch->descriptors[i].fd);
    return 0;
  }
};

struct PollFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    PollBatch &first;
    int timeout;
    unsigned long address, start;
    xv::routes::ScopedPollWait &wait;
    bool registering;
    xv::sync::PollTable *table;
    int ready = 0;
    unsigned long result = static_cast<unsigned long>(-1);
  };

  static void scan(Context &c) noexcept
  {
    c.ready = 0;
    for (auto *batch = &c.first; batch; batch = batch->next)
    {
      for (int i = 0; i < batch->count; ++i)
      {
        auto &descriptor = batch->descriptors[i];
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
        auto *file = batch->files[i];
        unsigned events =
            file ? xv::routes::fs_file_poll.send(file, c.registering ? c.table : nullptr)
                 : POLLNVAL;
        descriptor.revents = events & (static_cast<unsigned short>(descriptor.events) |
                                       POLLERR | POLLHUP | POLLNVAL);
        if (descriptor.revents)
        {
          ++c.ready;
        }
      }
    }
  }

  static bool complete(Context &c) noexcept
  {
    return c.ready || c.timeout == 0 ||
           (c.timeout > 0 && xv::routes::timer_clock_ticks.send() - c.start >=
                                 static_cast<unsigned long>(c.timeout) * 10000);
  }

  static bool copy_results(Context &c) noexcept
  {
    auto address = c.address;
    for (auto *batch = &c.first; batch; batch = batch->next)
    {
      const unsigned bytes = batch->count * sizeof(pollfd);
      if (bytes && xv::routes::vm_copy_out.send(c.memory, address, batch->descriptors, bytes) < 0)
        return false;
      address += bytes;
    }
    return true;
  }

  static void success(Context &c) noexcept
  {
    c.result = c.ready;
  }

  static bool killed(Context &) noexcept
  {
    return xv::routes::process_interrupted.send();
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
  if (count < 0)
    return -EINVAL;
  if (count && (!address || address > ~0UL - static_cast<unsigned long>(count) * sizeof(pollfd)))
    return -EFAULT;
  auto &memory = xv::routes::process_memory();
  PollBatches batches;
  if (const int error = batches.load(memory, address, count))
    return error;

  xv::routes::ScopedPollWait wait;
  const auto start = xv::routes::timer_clock_ticks.send();
  if (timeout > 0)
  {
    wait.set_deadline(start / 10000 + static_cast<unsigned>(timeout) +
                      (start % 10000 != 0));
  }
  bool registering = timeout != 0;
  auto *table = registering && count ? wait.table() : nullptr;
  PollFlow::Context context{memory, batches.first, timeout, address, start, wait, registering, table};
  (void)PollFlow::Graph::run<0>(context);
  return context.result;
}

XV_BOOT_SYSCALL(poll)
} // namespace xv::syscall
