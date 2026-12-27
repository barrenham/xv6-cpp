module;
#include "kernel/io/scheduler.h"
#include "kernel/io/characters.h"
#include "kernel/io/interrupt_routes.h"
#include "kernel/io/route_status.h"
#include "kernel/io/cpu_hardware.h"
#include "kernel/routing/boundary/kernel_work.h"
#include "kernel/io/sandbox.h"
#include "kernel/io/scheduler_task.h"
#include "kernel/io/volume.h"
#include "kernel/services/network/boundary/abi/netctl.h"
#include "kernel/services/network/boundary/abi/firewall.h"
#include "kernel/hardware/boundary/device_tree.h"
#include "kernel/services/process/boundary/execution.h"
#include "kernel/services/process/boundary/wait.h"
#include "kernel/services/sandbox/boundary/operation.h"
export module xv.routes;

export import xv.message_router;

export namespace xv::routes
{
void wire_services();
#define XV_MOUNTED_ROUTE(mount, owner, kind, name, ...) \
  inline constexpr auto &name = xv::routes::route_at<xv::routes::service_path(mount, #owner, #name), kind<__VA_ARGS__>>;
#define XV_ROUTE(owner, kind, name, ...) XV_MOUNTED_ROUTE("/" #owner, owner, kind, name, __VA_ARGS__)
#include "kernel/routing/boundary/routes.inc"
#undef XV_MOUNTED_ROUTE
#undef XV_ROUTE

inline void run_kernel_work(KernelWork work)
{
  switch (work)
  {
    case KernelWork::NetworkTimers: net_run_timers.send(); return;
    case KernelWork::SocketCollection: ipc_run_collector.send(); return;
    case KernelWork::FileReclaim: fs_run_reclaimer.send(); return;
    case KernelWork::DeviceHotplug: drivers_run_hotplug.send(); return;
  }
  __builtin_trap();
}
} // namespace xv::routes
