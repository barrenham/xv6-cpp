module;
#include "kernel/io/internet_socket.h"

export module xv.socket_routes;
import xv.layer_bridge;
import xv.message_router;
import xv.io;

export namespace xv::routes
{
using xv::bridge::Upward;
#define XV_ROUTE(owner, kind, name, ...) inline constinit kind<__VA_ARGS__> name;
#include "kernel/routing/boundary/contracts/socket_routes.inc"
#undef XV_ROUTE
}
