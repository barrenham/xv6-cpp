module;
#include "kernel/core/support/param.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/routing/internal/member_receiver.h"

module xv.memory_service;

import xv.memory_routes;
import xv.memory;
import xv.routes;
import xv.print;
import xv.address_space;
import xv.arch;

namespace xv::memory::service
{
#if XV_VM_SELF_TEST == 2 || XV_VM_SELF_TEST >= 5
namespace
{
#include "tests/kernel_memory_probe.h"
}
#endif
void wire_routes()
{
  using namespace xv::routes;
  wire_internal_services();
#if XV_VM_SELF_TEST == 2 || XV_VM_SELF_TEST >= 5
  memory_stack_probe.bind(run_memory_probe);
#endif
  memory_initialize_kernel.bind([](unsigned long device_tree, unsigned long gateway) {
    boot_initialize(configured_allocator_kind(), PhysicalAddress(device_tree));
    xv::print::printk("physical allocator: %s\n", allocator().name());
    set_trap_gateway_page(gateway);
    kernel_page_table().initialize();
  });
  memory_activate_kernel.bind([] { kernel_page_table().activate_hart(); });
#define XV_MEMORY_SERVICE(name, ...) memory_##name.bind(name);
#include "kernel/routing/boundary/contracts/memory_services.inc"
#undef XV_MEMORY_SERVICE
#define XV_ADDRESS_ROUTE(name, ...) vm_##name.bind(member_receiver<&AddressSpace::name>);
#include "kernel/routing/boundary/contracts/address_space_routes.inc"
#undef XV_ADDRESS_ROUTE
}
}
