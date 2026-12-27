module;
#include "kernel/io/scheduler.h"
#include "kernel/io/cpu_hardware.h"
#include "kernel/routing/boundary/upper/kernel_work.h"
#include "kernel/io/sandbox.h"
#include "kernel/io/scheduler_task.h"
#include "kernel/io/volume.h"
#include "kernel/services/network/boundary/abi/netctl.h"
#include "kernel/services/network/boundary/abi/firewall.h"
#include "kernel/lower/hardware/boundary/device_tree.h"
#include "kernel/services/process/boundary/execution.h"
#include "kernel/services/process/boundary/wait.h"
#include "kernel/services/sandbox/boundary/operation.h"
export module xv.routes;

export import xv.message_router;
import xv.layer_bridge;

export namespace xv::routes
{
using xv::bridge::Downward;
using xv::bridge::Upward;
#define XV_ROUTE(owner, kind, name, ...) inline constinit kind<__VA_ARGS__> name;
#define XV_BRIDGED_NOTIFICATION(owner, name, ...) inline constinit Notification<__VA_ARGS__> name;
#include "kernel/routing/boundary/upper/routes.inc"
#undef XV_BRIDGED_NOTIFICATION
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
