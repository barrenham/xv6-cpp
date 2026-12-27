export module xv.syscall;

export namespace xv::syscall
{
// Activate the built-in syscall plugins after the plugin manager is ready.
void wire_service_routes();
void initialize();
// Read a7, invoke a registered handler, and write the result to a0.
void dispatch();
} // namespace xv::syscall
