module xv.boot;

import :state;
import xv.print;
import xv.events;
import xv.routes;
import xv.route_status;
import xv.device_routes;
import xv.kernel_services;
import xv.memory_routes;
import xv.arch;

extern "C" [[noreturn]]
void enter_scheduler_stack(unsigned long top);

extern "C" [[noreturn]]
void
scheduler_on_stack() {
  xv::routes::scheduler_enter.send();
  __builtin_unreachable();
}

namespace xv::boot
{
namespace
{
constinit int started = 0;

void report_route_failure(const char *path, const char *message)
{
  xv::print::printk("routing: %s: %s\n", path, message);
  xv::print::panic("kernel route failure");
}

void discover_and_wire()
{
  xv::routes::wire_services();
  if (!xv::routes::hardware_discover.send(reinterpret_cast<const void *>(detail::device_tree())))
  {
    xv::print::panic("devices: invalid or unsupported device tree");
  }
  xv::routes::drivers_initialize_console.send();
  xv::print::initialize();
  xv::print::printk("\nxv6 kernel is booting\n\n");

  xv::routes::route_error = report_route_failure;

}

void initialize_memory()
{
  xv::routes::memory_initialize_kernel.send(detail::device_tree(), xv::routes::trap_gateway_page.send());
  xv::routes::memory_activate_kernel.send();
}

void initialize_services()
{
  using namespace xv::routes;
  drivers_publish_console_devices.send();
  xv::events::initialize();
  plugins_initialize.send();
  drivers_initialize_charsets.send();
  syscall_initialize.send();
  scheduler_initialize.send();
  sandbox_initialize.send();
  process_initialize.send();
  timer_initialize.send();
  xv::routes::trap_initialize_hart.send();
  xv::routes::timer_arm_hart.send();
  drivers_initialize_resources.send();
  interrupts_initialize.send();
  xv::routes::interrupts_initialize_hart.send(xv::routes::process_cpu_id.send());
  if (auto fault = xv::route_status::verify(); fault.missing)
  {
    xv::print::printk("routing: %s requires %s\n", fault.consumer, fault.missing);
    report_route_failure(fault.missing, fault.message);
  }
}

void initialize_root_storage()
{
  using namespace xv::routes;
  volume_initialize.send();
  fs_initialize.send();
  process_create_initial.send();
}

void initialize_bootstrap_hart()
{
  discover_and_wire();
  initialize_memory();
  initialize_services();
  initialize_root_storage();
}

void
initialize_secondary_hart() {
  // Pair with the bootstrap hart's release to observe initialized shared state.
  while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
  {
    asm volatile("nop");
  }

  xv::print::printk("hart %d starting\n", xv::routes::process_cpu_id.send());
  xv::routes::memory_activate_kernel.send();
  xv::routes::trap_initialize_hart.send();
  xv::routes::timer_arm_hart.send();
  xv::routes::interrupts_initialize_hart.send(xv::routes::process_cpu_id.send());
}
} // namespace

[[noreturn]]
void
run() {
  if (xv::arch::r_tp() == 0)
  {
    initialize_bootstrap_hart();
    __atomic_store_n(&started, 1, __ATOMIC_RELEASE);
  }
  else
  {
    initialize_secondary_hart();
  }

  xv::arch::mark_cpu_online(unsigned(xv::routes::process_cpu_id.send()));
  enter_scheduler_stack(xv::routes::trap_scheduler_stack_top.send());
}
} // namespace xv::boot
