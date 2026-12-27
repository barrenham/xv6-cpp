module;
#include "kernel/io/memory_types.h"
#include "kernel/routing/internal/member_receiver.h"
#include "kernel/io/address_space_handle.h"

export module xv.memory_routes;
import xv.vm_types;
import xv.routes;

export namespace xv::routes
{
#define XV_MEMORY_SERVICE(name, ...) \
  inline constexpr auto &memory_##name = route_at<KernelRoutePath{"/memory"} / #name, Request<__VA_ARGS__>>;
#include "kernel/services/memory/boundary/memory_services.inc"
#undef XV_MEMORY_SERVICE

#define XV_ADDRESS_ROUTE(name, ...) \
  inline constexpr auto &vm_##name = route_at<KernelRoutePath{"/memory/vm"} / #name, Request<__VA_ARGS__>>;
#include "kernel/services/memory/boundary/address_space_routes.inc"
#undef XV_ADDRESS_ROUTE

#define XV_MAPPING_ROUTE(name, signature) inline constexpr auto &mapping_##name = route_at<KernelRoutePath{"/memory/backing"} / #name, Request<signature>>;
#include "kernel/services/memory/boundary/mapping_routes.inc"
#undef XV_MAPPING_ROUTE

inline void wire_mapping_operations()
{
#define XV_MAPPING_ROUTE(name, signature) \
  mapping_##name.bind(member_receiver<&xv::memory::MappingBacking::name>);
#include "kernel/services/memory/boundary/mapping_routes.inc"
#undef XV_MAPPING_ROUTE
}

#define XV_VM_CLIENT_ROUTE(owner, name, signature, optional) \
  inline constexpr auto &name = route_at<service_path("/" #owner, #owner, #name), Request<signature>>;
#include "kernel/routing/boundary/contracts/vm_client_routes.inc"
#undef XV_VM_CLIENT_ROUTE
}
