module;
#include "kernel/io/filesystem_types.h"
#include "kernel/routing/internal/member_receiver.h"

export module xv.object_routes;

import xv.io;
import xv.message_router;

export namespace xv::routes
{
#define XV_OBJECT_ROUTE(name, signature) inline constexpr auto &io_object_##name = route_at<KernelRoutePath{"/io/object"} / #name, Request<signature>>;
#define XV_OBJECT_CUSTOM_ROUTE XV_OBJECT_ROUTE
#include "kernel/io/boundary/object_routes.inc"
#undef XV_OBJECT_ROUTE
#undef XV_OBJECT_CUSTOM_ROUTE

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
#define XV_OBJECT_CUSTOM_ROUTE(name, signature)
#include "kernel/io/boundary/object_routes.inc"
#undef XV_OBJECT_ROUTE
#undef XV_OBJECT_CUSTOM_ROUTE
}
}
