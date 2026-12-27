module;
#include "kernel/io/route_status.h"
#include "kernel/io/volume.h"

export module xv.route_status;

import xv.routes;
import xv.device_routes;
import xv.socket_routes;
import xv.kernel_services;
import xv.plugin_routes;
import xv.lower_messages;
import xv.memory_routes;
import xv.object_routes;

namespace xv::route_status
{
namespace
{
template <auto &Route>
void read_subscribers(Info &info)
{
  if constexpr (requires { Route.upper_subscribers(); })
  {
    info.upper = Route.upper_subscribers();
    info.lower = Route.lower_subscribers();
  }
  else
  {
    info.upper = Route.subscribers();
  }
}

struct Entry
{
  Info info;
  void (*read)(Info &);
};

template <auto &Upper, auto &Lower>
void read_notification(Info &info)
{
  info.upper = Upper.subscribers();
  info.lower = Lower.subscribers();
}

constexpr Entry entries[] = {
#define XV_ROUTE(receiver, kind, name, ...) \
  {{#name, #receiver, Kind::kind, 0, 0}, read_subscribers<xv::routes::name>},
#define XV_BRIDGED_NOTIFICATION(receiver, name, ...) \
  {{#name, #receiver, Kind::UpwardNotification, 0, 0}, \
   read_notification<xv::routes::name, xv::lower_messages::name>},
#include "kernel/routing/boundary/upper/routes.inc"
#undef XV_BRIDGED_NOTIFICATION
#include "kernel/routing/boundary/contracts/device_routes.inc"
#include "kernel/routing/boundary/contracts/socket_routes.inc"
#include "kernel/routing/boundary/contracts/plugin_routes.inc"
#undef XV_ROUTE
#define XV_KERNEL_ROUTE(owner, kind, name, ...) \
  {{#name, #owner, Kind::kind, 0, 0}, read_subscribers<xv::routes::name>},
#include "kernel/routing/boundary/contracts/kernel_routes.inc"
#undef XV_KERNEL_ROUTE
#define XV_OBJECT_ROUTE(name, signature) \
  {{"io_object_" #name, "io", Kind::Upward, 0, 0}, read_subscribers<xv::routes::io_object_##name>},
#include "kernel/routing/boundary/contracts/object_routes.inc"
#undef XV_OBJECT_ROUTE
  {{"io_object_device_control", "io", Kind::Upward, 0, 0},
   read_subscribers<xv::routes::io_object_device_control>},
  {{"io_object_executable_image", "io", Kind::Upward, 0, 0},
   read_subscribers<xv::routes::io_object_executable_image>},
#define XV_MAPPING_ROUTE(name, signature) \
  {{"mapping_" #name, "memory", Kind::Request, 0, 0}, read_subscribers<xv::routes::mapping_##name>},
#include "kernel/routing/boundary/contracts/mapping_routes.inc"
#undef XV_MAPPING_ROUTE
#define XV_MEMORY_SERVICE(name, ...) \
  {{"memory_" #name, "memory", Kind::Upward, 0, 0}, read_subscribers<xv::routes::memory_##name>},
#include "kernel/routing/boundary/contracts/memory_services.inc"
#undef XV_MEMORY_SERVICE
#define XV_ADDRESS_ROUTE(name, ...) \
  {{"vm_" #name, "memory", Kind::Upward, 0, 0}, read_subscribers<xv::routes::vm_##name>},
#include "kernel/routing/boundary/contracts/address_space_routes.inc"
#undef XV_ADDRESS_ROUTE
  {{"process_vm_synchronize", "process", Kind::Request, 0, 0},
   read_subscribers<xv::routes::process_vm_synchronize>},
  {{"process_vm_wake", "process", Kind::Request, 0, 0},
   read_subscribers<xv::routes::process_vm_wake>},
  {{"fs_reclaim_pages", "fs", Kind::Request, 0, 0},
   read_subscribers<xv::routes::fs_reclaim_pages>},
  {{"fs_reclaim_pages_slow", "fs", Kind::Request, 0, 0},
   read_subscribers<xv::routes::fs_reclaim_pages_slow>},
};
}

export bool read(unsigned index, Info &info)
{
  if (index >= sizeof(entries) / sizeof(entries[0]))
    return false;
  const auto &entry = entries[index];
  info = entry.info;
  entry.read(info);
  return true;
}
}
