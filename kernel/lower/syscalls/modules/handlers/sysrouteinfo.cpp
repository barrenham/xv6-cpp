module;
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/route_status.h"

export module xv.syscall.diagnostics;
import xv.memory_routes;
import xv.syscall.arguments;
import xv.kernel_services;
import xv.route_status;

namespace xv::syscall
{
unsigned long sys_routeinfo()
{
  int index;
  unsigned long destination;
  argument_integer(0, &index);
  argument_address(1, &destination);
  xv::route_status::Info info{};
  if (!xv::route_status::read(static_cast<unsigned>(index), info))
    return 0;
  return xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), destination, &info, sizeof(info)) < 0
             ? -EFAULT : 1;
}

XV_BOOT_SYSCALL(routeinfo)
}
