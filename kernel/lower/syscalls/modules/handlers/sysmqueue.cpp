module;
#include "kernel/io/ipc_types.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/io/mqueue.h"
#include "kernel/io/time.h"
#include "kernel/io/posix_errno.h"
export module xv.syscall.queues;
import xv.routes;
import xv.memory_routes;
import xv.kernel_services;
import xv.object_routes;
import xv.syscall.arguments;
import xv.io;

namespace xv::syscall
{
namespace
{
int
name_argument(char name[256]) {
  unsigned long address;
  argument_address(0, &address);
  for (unsigned i = 0; i < 256; ++i)
  {
    if (address + i < address ||
        xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), name + i, address + i, 1) < 0)
    {
      return -EFAULT;
    }
    if (!name[i])
    {
      return 0;
    }
  }
  return -ENAMETOOLONG;
}

xv::ipc::MessageQueue *
queue_argument(xv::fs::File *&file) {
  int descriptor;
  argument_integer(0, &descriptor);
  file = xv::routes::process_pin_current_file.from_lower(descriptor);
  return xv::routes::ipc_query_message_queue.from_lower(xv::routes::fs_file_object.from_lower(file));
}

int
deadline_argument(unsigned long address, unsigned long &deadline) {
  deadline = 0;
  if (!address)
  {
    return 0;
  }
  timespec value;
  if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), &value, address, sizeof(value)) < 0)
  {
    return -EFAULT;
  }
  if (value.tv_sec < 0 || value.tv_nsec < 0 || value.tv_nsec >= 1000000000)
  {
    return -EINVAL;
  }
  auto realtime = xv::routes::drivers_realtime_nanoseconds.local();
  auto monotonic = xv::routes::timer_clock_ticks.from_lower() / 10000;
  auto seconds = realtime / 1000000000;
  auto nanoseconds = realtime % 1000000000;
  if (static_cast<unsigned long>(value.tv_sec) < seconds ||
      (static_cast<unsigned long>(value.tv_sec) == seconds &&
       static_cast<unsigned long>(value.tv_nsec) <= nanoseconds))
  {
    deadline = 1;
    return 0;
  }
  // Saturate far-future times instead of overflowing signed seconds or ns.
  auto delta = static_cast<unsigned long>(value.tv_sec) - seconds;
  if (delta > (~0UL - monotonic - 1000) / 1000)
  {
    deadline = ~0UL;
    return 0;
  }
  long fraction = value.tv_nsec - long(nanoseconds);
  if (fraction < 0)
  {
    --delta;
    fraction += 1000000000;
  }
  deadline = monotonic + delta * 1000 + (fraction + 999999) / 1000000;
  if (!deadline)
  {
    deadline = 1;
  }
  return 0;
}
} // namespace

unsigned long
sys_mq_open() {
  int flags, mode;
  unsigned long address;
  argument_integer(1, &flags);
  argument_integer(2, &mode);
  argument_address(3, &address);
  char name[256];
  int error = name_argument(name);
  if (error)
  {
    return error;
  }
  mq_attr attributes;
  if ((flags & O_CREAT) && address &&
      xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), &attributes, address,
                                               sizeof(attributes)) < 0)
  {
    return -EFAULT;
  }
  auto *object = xv::routes::ipc_queue_open.from_lower(
      name, flags, mode, (flags & O_CREAT) && address ? &attributes : nullptr, error);
  if (!object)
  {
    return error;
  }
  auto *file = xv::routes::fs_file_allocate.from_lower();
  if (!file)
  {
    xv::routes::ipc_close_endpoint.from_lower(*object);
    return -ENFILE;
  }
  unsigned access = flags & O_ACCMODE;
  xv::routes::fs_file_bind_ipc_object.from_lower(*file, *object, flags & O_NONBLOCK, access != O_WRONLY,
                              access != O_RDONLY);
  int descriptor = xv::routes::install_current_fd_from_lower(file, FD_CLOEXEC);
  if (descriptor < 0)
  {
    xv::routes::fs_file_release.from_lower(file);
    return -EMFILE;
  }
  return descriptor;
}

unsigned long
sys_mq_unlink() {
  char name[256];
  int error = name_argument(name);
  return error ? error : xv::routes::ipc_queue_unlink.from_lower(name);
}

unsigned long
sys_mq_send() {
  xv::fs::File *file;
  auto *queue = queue_argument(file);
  if (!queue)
  {
    return -EBADF;
  }
  unsigned long address, bytes, time, deadline;
  int priority;
  argument_address(1, &address);
  argument_address(2, &bytes);
  argument_integer(3, &priority);
  argument_address(4, &time);
  int error = deadline_argument(time, deadline);
  if (error)
  {
    return error;
  }
  return xv::routes::ipc_queue_send.from_lower(*queue, address, bytes, unsigned(priority), xv::routes::fs_file_nonblocking.from_lower(*file), deadline);
}

unsigned long
sys_mq_receive() {
  xv::fs::File *file;
  auto *queue = queue_argument(file);
  if (!queue)
  {
    return -EBADF;
  }
  unsigned long address, bytes, priority, time, deadline;
  argument_address(1, &address);
  argument_address(2, &bytes);
  argument_address(3, &priority);
  argument_address(4, &time);
  int error = deadline_argument(time, deadline);
  if (error)
  {
    return error;
  }
  return xv::routes::ipc_queue_receive.from_lower(*queue, address, bytes, priority, xv::routes::fs_file_nonblocking.from_lower(*file), deadline);
}

unsigned long
sys_mq_getsetattr() {
  xv::fs::File *file;
  auto *queue = queue_argument(file);
  if (!queue)
  {
    return -EBADF;
  }
  unsigned long input, output;
  argument_address(1, &input);
  argument_address(2, &output);
  auto &memory = xv::routes::process_memory_from_lower();
  mq_attr next{}, previous{};
  if (input)
  {
    if (xv::routes::vm_copy_in.from_lower(memory, &next, input, sizeof(next)) < 0)
    {
      return -EFAULT;
    }
    if (next.mq_flags & ~long(O_NONBLOCK))
    {
      return -EINVAL;
    }
  }
  xv::routes::ipc_queue_attributes.from_lower(*queue, previous);
  // Validate the output before changing the shared open-description flags.
  if (output && xv::routes::vm_copy_out.from_lower(memory, output, &previous, sizeof(previous)) < 0)
  {
    return -EFAULT;
  }
  bool old =
      input ? xv::routes::fs_file_exchange_nonblocking.from_lower(file, next.mq_flags & O_NONBLOCK)
            : xv::routes::fs_file_nonblocking.from_lower(*file);
  previous.mq_flags = old ? O_NONBLOCK : 0;
  return output && xv::routes::vm_copy_out.from_lower(memory, output, &previous, sizeof(previous)) < 0 ? -EFAULT
                                                                            : 0;
}

unsigned long
sys_clock_gettime() {
  int clock;
  unsigned long address;
  argument_integer(0, &clock);
  argument_address(1, &address);
  if (clock != CLOCK_REALTIME && clock != CLOCK_MONOTONIC)
  {
    return -EINVAL;
  }
  auto nanoseconds = clock == CLOCK_REALTIME ? xv::routes::drivers_realtime_nanoseconds.local()
                                             : xv::routes::timer_clock_ticks.from_lower() * 100;
  timespec value{long(nanoseconds / 1000000000), long(nanoseconds % 1000000000)};
  return xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), address, &value, sizeof(value)) < 0
             ? -EFAULT
             : 0;
}

XV_BOOT_SYSCALL(mq_open)
XV_BOOT_SYSCALL(mq_unlink)
XV_BOOT_SYSCALL(mq_send, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(mq_receive, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(mq_getsetattr)
XV_BOOT_SYSCALL(clock_gettime)
} // namespace xv::syscall
