module;
#include "kernel/io/address_space_handle.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/core/support/flow.h"

#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/support/types.h"

export module xv.syscall.vm;
import xv.memory_routes;
import xv.kernel_services;

import xv.syscall.arguments;

namespace xv::syscall
{
#ifdef LAB_PGTBL

uint64 sys_pgpte(void)
{
  uint64 address;
  argument_address(0, &address);
  return xv::routes::vm_page_entry.from_lower(xv::routes::process_memory_from_lower(), address);
}

namespace
{
namespace flow = xv::flow;
struct KernelStatisticsFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    uint64 super_address, regular_address;
    uint64 super, regular;
    uint64 result = static_cast<uint64>(-1);
  };
  static bool copy_super(Context &c) noexcept
  {
    auto &memory = c.memory;
    return xv::routes::vm_copy_out.from_lower(memory, c.super_address, &c.super, sizeof(uint64)) >= 0;
  }
  static bool copy_regular(Context &c) noexcept
  {
    auto &memory = c.memory;
    return xv::routes::vm_copy_out.from_lower(memory, c.regular_address, &c.regular, sizeof(uint64)) >= 0;
  }
  static void success(Context &c) noexcept { c.result = 0; }
  struct Super;
  struct Regular;
  struct Success;
  using Graph =
      flow::graph<Super,
                  flow::types<flow::node<Super, flow::noop,
                                         flow::branch<flow::condition<&copy_super>,
                                                      flow::go<Regular>, flow::stop>>,
                              flow::node<Regular, flow::noop,
                                         flow::branch<flow::condition<&copy_regular>,
                                                      flow::go<Success>, flow::stop>>,
                              flow::node<Success, flow::action<&success>, flow::stop>>>;
};

} // namespace

uint64 sys_ksupernpte()
{
  auto counts = xv::routes::memory_kernel_statistics.from_lower();
  uint64 super = counts.leaves_1g + counts.leaves_2m, regular = counts.leaves_4k;
  auto &memory = xv::routes::process_memory_from_lower();
  uint64 super_address, regular_address;
  argument_address(0, &super_address);
  argument_address(1, &regular_address);
  KernelStatisticsFlow::Context context{memory, super_address, regular_address, super,
                                        regular};
  (void)KernelStatisticsFlow::Graph::run<0>(context);
  return context.result;
}
#endif

#ifdef LAB_PGTBL
XV_BOOT_SYSCALL(pgpte)
XV_BOOT_SYSCALL(ksupernpte)
#endif
} // namespace xv::syscall
