module xv.boot;

import :state;
import xv.print;
import xv.events;
import xv.layer_bridge;
import xv.lower_messages;
import xv.routes;
import xv.device_routes;
import xv.kernel_services;
import xv.memory_routes;
import xv.arch;

extern "C" [[noreturn]]
void enter_scheduler_stack(unsigned long top);

extern "C" [[noreturn]]
void
scheduler_on_stack() {
  xv::routes::scheduler_enter.from_lower();
  __builtin_unreachable();
}

namespace xv::boot
{
namespace
{
constinit int started = 0;

template <class Route>
bool connected(const Route &route)
{
  if constexpr (requires { route.upper_subscribers(); })
    return route.upper_subscribers() && route.lower_subscribers();
  else
    return route.subscribers();
}

template <class... Routes>
void require_routes(const char *phase, const Routes &...routes)
{
  if (!(connected(routes) && ...))
    xv::print::panic(phase);
}

void discover_and_wire()
{
  xv::bridge::wire_services();
  xv::bridge::initialize();
  if (!xv::routes::hardware_discover.send(reinterpret_cast<const void *>(detail::device_tree())))
  {
    xv::print::panic("devices: invalid or unsupported device tree");
  }
  xv::routes::drivers_initialize_console.send();
  xv::print::initialize();
  xv::print::printk("\nxv6 kernel is booting\n\n");

  using namespace xv::routes;
  require_routes("boot: memory registrations missing", hardware_description, memory_allocate_page,
                 memory_allocate_stack, process_vm_synchronize, process_vm_wake);
}

void initialize_memory()
{
  xv::routes::memory_initialize_kernel.send(detail::device_tree(), xv::routes::trap_gateway_page.send());
  xv::routes::memory_activate_kernel.send();
}

void initialize_services()
{
  using namespace xv::routes;
  require_routes("boot: execution registrations missing", xv::lower_messages::system_call,
                 xv::lower_messages::external_interrupt, timer_interrupt, scheduler_enter,
                 process_execution_dispatch, scheduler_task_retirable,
                 process_poll_open, process_poll_watch, process_prepare_user_return,
                 sandbox_attach, sandbox_detach, sandbox_authorize, sandbox_inspect, sandbox_restrict);
  xv::events::initialize();
  plugins_initialize.send();
  syscall_initialize.send();
  scheduler_initialize.send();
  sandbox_initialize.send();
  process_initialize.send();
  timer_initialize.send();
  xv::routes::trap_initialize_hart.send();
  xv::routes::timer_arm_hart.send();
  drivers_initialize_interrupts.send();
  xv::routes::drivers_initialize_hart.send(xv::routes::process_cpu_id.send());
}

void initialize_root_storage()
{
  using namespace xv::routes;
  require_routes("boot: root storage registrations missing", boot_drivers, publish_disk,
                 volume_acquire, block_transfer, fs_create_boot_disk, fs_create_fs_resources);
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
  xv::routes::drivers_initialize_hart.send(xv::routes::process_cpu_id.send());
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
