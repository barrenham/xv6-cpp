module;
#include "kernel/io/plugins.h"

export module xv.plugin_routes;

import xv.layer_bridge;

export namespace xv::routes
{
using xv::bridge::Downward;
using xv::bridge::Upward;
#define XV_ROUTE(owner, kind, name, ...) inline constinit kind<__VA_ARGS__> name;
#include "kernel/routing/boundary/contracts/plugin_routes.inc"
#undef XV_ROUTE
}
