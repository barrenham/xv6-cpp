module;
#include "kernel/io/internet_socket.h"

export module xv.socket_routes;
import xv.message_router;
import xv.io;

export namespace xv::routes
{
#define XV_MOUNTED_ROUTE(mount, owner, kind, name, ...) \
  inline constexpr auto &name = xv::routes::route_at<xv::routes::service_path(mount, #owner, #name), kind<__VA_ARGS__>>;
#define XV_ROUTE(owner, kind, name, ...) XV_MOUNTED_ROUTE("/" #owner, owner, kind, name, __VA_ARGS__)
#include "kernel/routing/boundary/contracts/socket_routes.inc"
#undef XV_MOUNTED_ROUTE
#undef XV_ROUTE
}
