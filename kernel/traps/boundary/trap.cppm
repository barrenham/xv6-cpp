export module xv.trap;
export import :event;
export import :dispatch;
export import :controller;

export namespace xv::trap
{
void wire_service_routes();
void initialize_hart();
void arm_deadline_earlier(unsigned long deadline);
unsigned long monotonic_milliseconds();
void arm_local_timer_earlier(unsigned long milliseconds_from_now);
void enable_local_interrupts();
unsigned long scheduler_stack_top();
unsigned long user_frame_address();
void prepare_return();
[[noreturn]] void return_to_user();
} // namespace xv::trap
