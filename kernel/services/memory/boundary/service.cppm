module;
#include "kernel/io/memory_types.h"

export module xv.memory_service;
import xv.memory;
import xv.address_space;

export namespace xv::memory::service
{
void wire_internal_services();
void wire_routes();
void *allocate_page(unsigned order);
void free_page(void *, unsigned order);
void retain_page(void *);
void release_page(void *);
void revoke_page(void *);
unsigned long free_pages();
void info(unsigned long &total_kib, unsigned long &free_kib);
BootImage boot_image();
unsigned long revoked_pages();
void enable_file_reclaim();
bool executable_address(unsigned long address);
unsigned long allocate_module(unsigned long bytes);
void discard_module(unsigned long base);
bool protect_module(unsigned long base, unsigned long offset, unsigned permissions);
bool in_stack_window(unsigned long address);
bool stack_margin_mapped(unsigned long lowest);
bool grow_stack(unsigned long base, unsigned long lowest);
FaultResult handle_stack_fault(unsigned long base, unsigned long stack, unsigned long fault,
                              FaultAccess access);
void print_page_table(PageTable);
AddressSpace *create_address_space();
void destroy_address_space(AddressSpace *);
void *allocate_object(unsigned long bytes, unsigned long alignment);
bool free_object(void *);
unsigned long allocate_stack();
void free_stack(unsigned long base);
unsigned trim_stack(unsigned long base, unsigned long lowest);
void initialize_process_objects(unsigned long bytes, unsigned long alignment);
void *allocate_process_object();
void free_process_object(void *);
auto kernel_statistics() -> decltype(kernel_page_table().statistics());
}
