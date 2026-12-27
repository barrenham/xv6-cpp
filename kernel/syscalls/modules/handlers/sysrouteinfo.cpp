module;
#include "kernel/syscalls/boundary/boot_plugin.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/route_status.h"

export module xv.syscall.diagnostics;
import xv.memory_routes;
import xv.syscall.arguments;
import xv.kernel_services;
import xv.routes;

namespace xv::syscall
{
unsigned long sys_routeinfo()
{
  int index;
  unsigned long destination;
  argument_integer(0, &index);
  argument_address(1, &destination);
  const auto query = static_cast<unsigned>(index);
  if (query & xv::route_status::PathQuery)
  {
    xv::route_status::PathInfo info{};
    if (!xv::routes::routing_read_path.send(query, info))
      return 0;
    return xv::routes::vm_copy_out.send(xv::routes::process_memory(), destination,
                                              &info, sizeof(info)) < 0 ? -EFAULT : 1;
  }
  xv::route_status::Info info{};
  if (!xv::routes::routing_read_info.send(query, info))
    return 0;
  return xv::routes::vm_copy_out.send(xv::routes::process_memory(), destination, &info, sizeof(info)) < 0
             ? -EFAULT : 1;
}

XV_BOOT_SYSCALL(routeinfo)
}
