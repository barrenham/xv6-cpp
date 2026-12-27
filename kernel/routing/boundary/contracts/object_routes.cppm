module;
#include "kernel/io/filesystem_types.h"
#include "kernel/routing/internal/member_receiver.h"

export module xv.object_routes;

import xv.io;
import xv.layer_bridge;

export namespace xv::routes
{
#define XV_OBJECT_ROUTE(name, signature) inline constinit xv::bridge::Upward<signature> io_object_##name;
#include "kernel/routing/boundary/contracts/object_routes.inc"
#undef XV_OBJECT_ROUTE

inline constinit xv::bridge::Upward<int(xv::io::IoObject *, unsigned, xv::io::Buffer)>
    io_object_device_control;
inline constinit xv::bridge::Upward<xv::fs::ExecutableImage(xv::io::IoObject *)>
    io_object_executable_image;

template <class Interface>
Interface *query_object(xv::io::IoObject *object)
{
  return object ? static_cast<Interface *>(io_object_capability.send(*object, Interface::Id))
                : nullptr;
}

inline void wire_object_operations()
{
  io_object_device_control.bind([](xv::io::IoObject *object, unsigned request, xv::io::Buffer buffer) {
    auto *control = xv::io::query<xv::io::DeviceControl>(object);
    return control ? control->ioctl(request, buffer) : -1;
  });
  io_object_executable_image.bind([](xv::io::IoObject *object) {
    auto *image = xv::io::query<xv::io::ExecutableData>(object);
    return image ? xv::fs::ExecutableImage{image->bytes(), image->length(), image->name()}
                 : xv::fs::ExecutableImage{};
  });
#define XV_OBJECT_ROUTE(name, signature) \
  io_object_##name.bind(member_receiver<&xv::io::IoObject::name>);
#include "kernel/routing/boundary/contracts/object_routes.inc"
#undef XV_OBJECT_ROUTE
}
}
