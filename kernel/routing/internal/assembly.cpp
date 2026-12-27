module;
#include "kernel/hardware/boundary/device_tree.h"
#include "kernel/hardware/boundary/pci.h"

module xv.routes;

import xv.arch;
import xv.route_status;
import xv.device_routes;
import xv.object_routes;
import xv.memory_routes;
import xv.memory_service;
import xv.drivers;
import xv.characters;
import xv.interrupts;
import xv.fs;
import xv.ipc;
import xv.net;
import xv.plugins;
import xv.process;
import xv.sandbox;
import xv.scheduler;
import xv.syscall;
import xv.timer;
import xv.trap;
import xv.volume;

namespace xv::routes
{
void
wire_services()
{
  xv::route_status::wire_routes();
  hardware_cpu_info.bind(xv::arch::cpu_hardware);
  hardware_discover.bind(xv::hardware::initialize);
  plugins_initialize.bind(xv::plugins::initialize);
  hardware_enable_pci_function.bind(xv::hardware::enable_pci_function);
  hardware_description.bind(xv::hardware::description);
  hardware_pci_interrupt.bind([](unsigned slot, unsigned function, unsigned pin) {
    return xv::hardware::pci_interrupt(xv::hardware::description().pci, slot, function, pin);
  });
  xv::memory::service::wire_routes();
  wire_mapping_operations();
  wire_object_operations();
  xv::drivers::wire_service_routes();
  xv::characters::wire_routes();
  xv::interrupts::wire_routes();
  xv::fs::wire_service_routes();
  xv::process::wire_service_routes();
  xv::sandbox::wire_routes();
  xv::trap::wire_service_routes();
  xv::ipc::wire_service_routes();
  xv::syscall::wire_service_routes();
  xv::scheduler::wire_routes();
  xv::timer::wire_routes();
  xv::net::wire_kernel_routes();
  xv::volume::wire_routes();
}

} // namespace xv::routes
