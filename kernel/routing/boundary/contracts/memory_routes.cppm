module;
#include "kernel/io/memory_types.h"
#include "kernel/routing/internal/member_receiver.h"
#include "kernel/io/address_space_handle.h"

export module xv.memory_routes;
import xv.vm_types;
import xv.routes;
import xv.layer_bridge;

export namespace xv::routes
{
#define XV_MEMORY_SERVICE(name, ...) \
  inline constinit xv::bridge::Upward<__VA_ARGS__> memory_##name;
#include "kernel/routing/boundary/contracts/memory_services.inc"
#undef XV_MEMORY_SERVICE

#define XV_ADDRESS_ROUTE(name, ...) \
  inline constinit xv::bridge::Upward<__VA_ARGS__> vm_##name;
#include "kernel/routing/boundary/contracts/address_space_routes.inc"
#undef XV_ADDRESS_ROUTE

#define XV_MAPPING_ROUTE(name, signature) inline constinit Request<signature> mapping_##name;
#include "kernel/routing/boundary/contracts/mapping_routes.inc"
#undef XV_MAPPING_ROUTE

inline void wire_mapping_operations()
{
#define XV_MAPPING_ROUTE(name, signature) \
  mapping_##name.bind(member_receiver<&xv::memory::MappingBacking::name>);
#include "kernel/routing/boundary/contracts/mapping_routes.inc"
#undef XV_MAPPING_ROUTE
}

// Subscribed only in diagnostic kernels.
inline constinit xv::bridge::Upward<void(unsigned long)> memory_stack_probe;

// The process service owns thread scheduling and the hart-entry protocol.
inline constinit Request<bool(const xv::memory::AddressSpace &)> process_vm_synchronize;
inline constinit Request<void(const xv::memory::AddressSpace &)> process_vm_wake;
inline constinit Request<unsigned(unsigned)> fs_reclaim_pages;
inline constinit Request<unsigned(unsigned)> fs_reclaim_pages_slow;

}
