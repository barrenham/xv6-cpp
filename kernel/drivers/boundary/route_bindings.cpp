module;
#include "kernel/routing/internal/member_receiver.h"

module xv.drivers;

import xv.kernel_services;
import xv.routes;
import xv.device_routes;
import xv.io;
import :tty;

#include "kernel/drivers/boundary/device_receivers.h"

namespace xv::drivers
{
void wire_hotplug_worker();
void wire_irq_delivery();
void wire_charset_routes();

void wire_service_routes()
{
  using namespace xv::routes;
  wire_hotplug_worker();
  wire_irq_delivery();
  wire_charset_routes();
  drivers_pin_terminal.bind([](void *terminal) -> void * {
    return static_cast<Tty *>(terminal)->pin_terminal();
  });
  drivers_initialize_console.bind(initialize_console);
  drivers_publish_console_devices.bind(publish_console_devices);
  drivers_initialize_resources.bind(initialize_resources);
  drivers_resource_irq.bind(resource_irq);
  console_put_sync.bind([](int byte) { console().put_sync(byte); });
  xv::routes::drivers_boot_time_seconds.bind(boot_time_seconds);
  xv::routes::drivers_can_power_off.bind(can_power_off);
  xv::routes::drivers_named_pty_ids.bind(named_pty_ids);
  xv::routes::drivers_named_pty_owner.bind(named_pty_owner);
  xv::routes::drivers_power_off.bind(power_off);
  xv::routes::drivers_realtime_nanoseconds.bind(realtime_nanoseconds);
  xv::routes::drivers_realtime_seconds.bind(realtime_seconds);
  xv::routes::drivers_reboot.bind(reboot);
  xv::routes::drivers_release_named_pty.bind(release_named_pty);
  xv::routes::drivers_retain_named_pty.bind(retain_named_pty);
  xv::routes::drivers_synchronize_code.bind(synchronize_code);
  xv::routes::terminal_timer.bind(xv::drivers::terminal_timer_tick);
  xv::routes::boot_drivers.bind(xv::drivers::initialize_boot_modules);
  xv::routes::start_device_monitor.bind(xv::drivers::start_hotplug_worker);
  xv::routes::driver_control.bind(xv::drivers::module_control);
  xv::routes::ethernet_count.bind(xv::drivers::network_device_count);
  xv::routes::ethernet_device.bind(xv::drivers::network_device);
  xv::routes::ethernet_receiver.bind(xv::drivers::initialize_network);
  detail::wire_ethernet_operations();
  detail::wire_storage_operations();
  xv::routes::console_device.bind(xv::drivers::console);
  xv::routes::open_pty.bind(xv::drivers::create_pty);
  xv::routes::open_named_pty.bind(xv::drivers::open_named_pty);
}
}
