module xv.trap:platform;
import :event;

namespace xv::trap::detail
{
void *take_stack_frame();
TrapEvent snapshot();
void install_kernel_vector();
bool has_process();
bool killed();
void deliver_signals();
void request_kill();
[[noreturn]] void exit_current(int status);
void yield_current();
bool scheduler_timer_tick();
void save_user_pc(Word pc);
void advance_user_pc(Word bytes);
void enable_interrupts();
void dispatch_system_call();
bool dispatch_external_interrupt();
bool resolve_page_fault(Word address, MemoryAccess access);
void report_user_fault(const TrapEvent &event);
[[noreturn]] void fatal(const char *message, const TrapEvent &event);
void prepare_user_return();
Word user_page_table_token();
void restore_kernel(const TrapEvent &event);
[[noreturn]] void enter_user(Word page_table_token);
bool dispatch_timer_clock();
void service_timer_devices(bool periodic);
void account_timer(bool from_user);
void account_deadline_interrupt();
void account_external_interrupt();
} // namespace xv::trap::detail
