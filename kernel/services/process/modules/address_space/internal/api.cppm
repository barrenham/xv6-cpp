module;
#include "kernel/io/address_space_handle.h"

module xv.process:address_space;

namespace xv::process
{
bool synchronize_address_space(const xv::memory::AddressSpace &);
void wake_address_space(const xv::memory::AddressSpace &);
void wait_address_space(const xv::memory::AddressSpace &);
void leave_user_mappings();
void enter_user_mappings();
void synchronize_file_mappings();
} // namespace xv::process
