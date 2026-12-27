module;

#include "kernel/core/support/types.h"
#include "kernel/services/process/boundary/execution.h"

module xv.syscall.arguments;
import xv.memory_routes;
import xv.kernel_services;
import xv.routes;

import xv.print;

namespace xv::syscall
{
// Fetch the uint64 at addr from the current process.
int fetch_address(uint64 addr, uint64 *ip)
{
  // Argument vectors may live in mmap regions (including a mapped stack).
  // AddressSpace validates overflow, region permissions and actual user PTEs;
  // the ordinary heap end is not the process's complete virtual address limit.
  if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), ip, addr, sizeof(*ip)) != 0)
  {
    return -1;
  }
  return 0;
}

// Fetch the nul-terminated string at addr from the current process.
// Returns length of string, not including nul, or -1 for error.
int fetch_string(uint64 addr, char *buf, int max)
{
  if (xv::routes::vm_copy_string.from_lower(xv::routes::process_memory_from_lower(), buf, addr, max) < 0)
  {
    return -1;
  }
  int length = 0;
  while (buf[length])
  {
    ++length;
  }
  return length;
}

static uint64 argument_raw(int n)
{
  if (n >= 0 && n < 6)
    return xv::routes::process_syscall_arguments.from_lower().values[n];
  xv::print::panic("argument_raw");
  return -1;
}

// Fetch the nth 32-bit system call argument.
void argument_integer(int n, int *ip)
{
  *ip = argument_raw(n);
}

// Retrieve an argument as a pointer.
// Doesn't check for legality, since
// copyin/copyout will do that.
void argument_address(int n, uint64 *ip)
{
  *ip = argument_raw(n);
}

// Fetch the nth word-sized system call argument as a null-terminated string.
// Copies into buf, at most max.
// Returns string length if OK (not including nul), -1 if error.
int argument_string(int n, char *buf, int max)
{
  uint64 addr;
  argument_address(n, &addr);
  return fetch_string(addr, buf, max);
}

} // namespace xv::syscall
