module xv.memory_service:internal_routes;
import xv.address_space;
import xv.message_router;

namespace xv::memory::service::internal
{
inline constinit xv::routes::Request<void(unsigned long, unsigned long)> initialize_process_objects;
inline constinit xv::routes::Request<void *()> allocate_process_object;
inline constinit xv::routes::Request<void(void *)> free_process_object;
inline constinit xv::routes::Request<void *(unsigned long, unsigned long)> allocate_object;
inline constinit xv::routes::Request<bool(void *)> free_object;
inline constinit xv::routes::Request<AddressSpace *()> create_address_space;
inline constinit xv::routes::Request<void(AddressSpace *)> destroy_address_space;
void wire_objects();
}
