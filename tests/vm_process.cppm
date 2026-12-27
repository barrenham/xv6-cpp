// Compile the real address-space owner without unrelated process services.
export module xv.process;
export import xv.address_space;
import xv.memory_routes;

export namespace xv::process
{
using xv::memory::AddressSpace;
using AddressSpaceSyncHook = void (*)(const AddressSpace &);
void set_address_space_sync_hook(AddressSpaceSyncHook);
void initialize_address_space_routes();
}

namespace xv::process
{
namespace { AddressSpaceSyncHook sync_hook = nullptr; }
void set_address_space_sync_hook(AddressSpaceSyncHook hook)
{
  __atomic_store_n(&sync_hook, hook, __ATOMIC_RELEASE);
}
bool synchronize_address_space(const AddressSpace &space)
{
  // Hosted threads have coherent translations; the guest exercises hart fences.
  if (auto hook = __atomic_load_n(&sync_hook, __ATOMIC_ACQUIRE)) hook(space);
  return true;
}
void wake_address_space(const AddressSpace &) {}
void initialize_address_space_routes()
{
  xv::routes::process_vm_synchronize.bind(synchronize_address_space);
  xv::routes::process_vm_wake.bind(wake_address_space);
}
}
