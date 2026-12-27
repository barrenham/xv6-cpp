module;
#include "kernel/core/support/placement_new.hpp"
module xv.memory_service;

import :internal_routes;
import :objects;
import xv.address_space;
import xv.memory;
import xv.print;

namespace xv::memory::service::internal
{
namespace
{
#if XV_DEFAULT_SLAB_BITMAP
constinit xv::memory::BitmapSlabCache descriptors;
#else
constinit xv::memory::FreeListSlabCache descriptors;
#endif
int descriptors_ready = 0;
unsigned long descriptor_bytes = 0, descriptor_alignment = 0;


void initialize_process_objects_handler(unsigned long bytes, unsigned long alignment)
{
  int expected = 0;
  if (__atomic_compare_exchange_n(&descriptors_ready, &expected, 1, false,
                                  __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
  {
    if (!descriptors.initialize(xv::memory::allocator(), bytes, alignment, 0))
    {
      xv::print::panic("process descriptors: invalid slab layout");
    }
    descriptor_bytes = bytes;
    descriptor_alignment = alignment;
    __atomic_store_n(&descriptors_ready, 2, __ATOMIC_RELEASE);
  }
  else
  {
    while (__atomic_load_n(&descriptors_ready, __ATOMIC_ACQUIRE) != 2)
    {
    }
  }
  if (descriptor_bytes != bytes || descriptor_alignment != alignment)
  {
    xv::print::panic("process descriptors: inconsistent slab layout");
  }
}

void *allocate_process_object_handler()
{
  return descriptors.allocate();
}

void free_process_object_handler(void *object)
{
  if (!descriptors.deallocate(object))
  {
    xv::print::panic("process descriptors: invalid free");
  }
}

AddressSpace *create_address_space_handler()
{
  static_assert(sizeof(AddressSpace) <= 4096);
  void *storage;
  if constexpr (sizeof(AddressSpace) <= 2048)
    storage = xv::memory::allocate_object(sizeof(AddressSpace), alignof(AddressSpace));
  else
    storage = allocator().allocate(0);
  return storage ? new (storage) AddressSpace{} : nullptr;
}

void destroy_address_space_handler(AddressSpace *space)
{
  if (!space)
    return;
  space->reset();
  space->~AddressSpace();
  if constexpr (sizeof(AddressSpace) <= 2048)
    xv::memory::deallocate_object(space);
  else
    allocator().deallocate(space, 0);
}

void *allocate_object_handler(unsigned long bytes, unsigned long alignment)
{
  return xv::memory::allocate_object(bytes, alignment);
}
bool free_object_handler(void *object) { return xv::memory::deallocate_object(object); }
} // namespace

void wire_objects()
{
  initialize_process_objects.bind(initialize_process_objects_handler);
  allocate_process_object.bind(allocate_process_object_handler);
  free_process_object.bind(free_process_object_handler);
  allocate_object.bind(allocate_object_handler);
  free_object.bind(free_object_handler);
  create_address_space.bind(create_address_space_handler);
  destroy_address_space.bind(destroy_address_space_handler);
}
}
