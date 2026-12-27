module;
#include "kernel/io/driver_types.h"

export module xv.device_routes;

import xv.io;
import xv.routes;
import xv.layer_bridge;

export namespace xv::routes
{
using xv::bridge::Downward;
using xv::bridge::Upward;
#define XV_ROUTE(owner, kind, name, ...) inline constinit kind<__VA_ARGS__> name;
#include "kernel/routing/boundary/contracts/device_routes.inc"
#undef XV_ROUTE

} // namespace xv::routes
