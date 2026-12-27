module;
#include "kernel/io/scheduler_task.h"

module xv.process:manager.storage.platform;

namespace xv::process::detail
{
xv::scheduling::Task *create_scheduling_task(xv::scheduling::Execution);
void destroy_scheduling_task(xv::scheduling::Task &);
bool scheduling_task_retirable(const xv::scheduling::Task &);
void arm_deadline_timer(unsigned long milliseconds);
void synchronize_kernel_mappings();
void initialize_process_objects(unsigned long bytes, unsigned long alignment);
void *allocate_process_object();
void free_process_object(void *object);
void *allocate_process_page();
void free_process_page(void *page);
unsigned long allocate_kernel_stack();
void free_kernel_stack(unsigned long address);
[[noreturn]] void storage_fail(const char *message);
} // namespace xv::process::detail
