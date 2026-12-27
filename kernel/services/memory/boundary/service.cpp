module;
#include "kernel/io/memory_types.h"
#include "kernel/core/arch/riscv/register_constants.h"
module xv.memory_service;
import xv.memory;
import xv.address_space;
import xv.memory_routes;
import xv.routes;
import :internal_routes;
import :objects;

namespace xv::memory::service
{
void wire_internal_services()
{
  internal::wire_objects();
}

void initialize_process_objects(unsigned long bytes, unsigned long alignment)
{
  return internal::initialize_process_objects.send(bytes, alignment);
}

void * allocate_process_object()
{
  return internal::allocate_process_object.send();
}

void free_process_object(void *object)
{
  return internal::free_process_object.send(object);
}

void * allocate_object(unsigned long bytes, unsigned long alignment)
{
  return internal::allocate_object.send(bytes, alignment);
}

bool free_object(void *object)
{
  return internal::free_object.send(object);
}

AddressSpace * create_address_space()
{
  return internal::create_address_space.send();
}

void destroy_address_space(AddressSpace *space)
{
  return internal::destroy_address_space.send(space);
}

void *allocate_page(unsigned order)
{
  return xv::memory::allocator().allocate(order);
}

void free_page(void *page, unsigned order)
{
  xv::memory::allocator().deallocate(page, order);
}

unsigned long allocate_stack()
{
  return xv::memory::kernel_page_table().allocate_process_stack();
}

void free_stack(unsigned long address)
{
  xv::memory::kernel_page_table().free_process_stack(address);
}


void retain_page(void *page) { allocator().retain_page(page); }
void release_page(void *page) { allocator().release_page(page); }
unsigned trim_stack(unsigned long base, unsigned long lowest)
{
  return kernel_page_table().trim_process_stack(base, lowest);
}
void revoke_page(void *page) { allocator().revoke_page(page); }
unsigned long free_pages() { return allocator().free_pages(); }
void info(unsigned long &total_kib, unsigned long &free_kib)
{
  const auto &layout = allocator().layout();
  total_kib = 0;
  for (unsigned i = 0; i < layout.usable_count(); ++i)
    total_kib += layout.usable(i).page_count() * 4;
  free_kib = allocator().free_pages() * 4;
}
BootImage boot_image()
{
  const auto image = xv::memory::boot_image();
  return {image.begin().pointer(), image.size()};
}
unsigned long revoked_pages() { return revoked_page_count(); }
void enable_file_reclaim()
{
  set_page_reclaimer([](unsigned target) { return xv::routes::fs_reclaim_pages.send(target); });
  set_slow_page_reclaimer([](unsigned target) { return xv::routes::fs_reclaim_pages_slow.send(target); });
}
bool executable_address(unsigned long address)
{
  LargestPagePolicy policy;
  Sv39PageTable table(const_cast<void *>(kernel_page_table().root()), allocator(), policy);
  PageTranslation translation;
  return table.translate(address, translation) && (translation.permissions & PTE_X);
}
unsigned long allocate_module(unsigned long bytes) { return kernel_page_table().allocate_module(bytes); }
void discard_module(unsigned long base) { kernel_page_table().discard_module(base); }
bool protect_module(unsigned long base, unsigned long offset, unsigned permissions)
{
  return kernel_page_table().protect_module(base, offset, permissions);
}
bool in_stack_window(unsigned long address)
{
  return kernel_page_table().in_stack_window(address);
}

bool stack_margin_mapped(unsigned long lowest)
{
  // The running owner pins the leaf tables. The stack is committed as a
  // contiguous suffix, so checking its lowest requested page is sufficient.
  auto *table = static_cast<PageTable>(const_cast<void *>(kernel_page_table().root()));
  auto *entry = walk_entry(table, lowest & ~(PGSIZE - 1UL), 0);
  return entry && (__atomic_load_n(entry, __ATOMIC_ACQUIRE) & PTE_V);
}

bool grow_stack(unsigned long base, unsigned long lowest)
{
  return kernel_page_table().grow_process_stack(base, lowest);
}
FaultResult handle_stack_fault(unsigned long base, unsigned long stack, unsigned long fault,
                               FaultAccess access)
{
  return kernel_page_table().handle_stack_fault(base, stack, fault, access, [] {
    return xv::routes::trap_take_stack_frame.send();
  });
}
void print_page_table(PageTable table) { xv::memory::print_page_table(table); }
auto kernel_statistics() -> decltype(kernel_page_table().statistics())
{
  return kernel_page_table().statistics();
}
}
