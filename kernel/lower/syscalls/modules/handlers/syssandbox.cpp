module;
#include "kernel/io/posix_errno.h"
#include "kernel/io/sandbox.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"

export module xv.syscall.sandbox;
import xv.kernel_services;
import xv.memory_routes;
import xv.routes;
import xv.syscall.arguments;

namespace xv::syscall
{
unsigned long sys_sandboxctl()
{
  int operation;
  unsigned long address;
  argument_integer(0, &operation);
  argument_address(1, &address);

  const int pid = xv::routes::process_task_id.from_lower();
  using namespace xv::sandbox_abi;
  if (operation == Get)
  {
    Info info;
    const auto result = xv::routes::sandbox_inspect.from_lower(pid, info);
    if (result < 0)
      return result;
    return xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(),
               address, &info, sizeof(info)) < 0 ? -EFAULT : 0;
  }
  if (operation == Restrict)
  {
    Denials rules;
    if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(),
           &rules, address, sizeof(rules)) < 0)
      return -EFAULT;
    return xv::routes::sandbox_restrict.from_lower(pid, rules);
  }
  return -EINVAL;
}

XV_BOOT_SYSCALL(sandboxctl)
}
