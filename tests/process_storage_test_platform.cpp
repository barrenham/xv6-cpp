module;
#include "kernel/io/scheduler_task.h"
#include <atomic>
#include <cstdlib>
#include "kernel/core/support/param.h"
#include "tests/process_storage_test_hooks.h"

module xv.process;
import :manager.storage.platform;
import :arch.internal.cpu;
import xv.scheduler;

namespace
{
std::atomic<int> live_pages{0};
std::atomic<int> budget{-1};
constinit xv::process::CpuState test_cpus[NCPU]{};
} // namespace

namespace xv::process::detail
{
void synchronize_kernel_mappings()
{
}

void arm_deadline_timer(unsigned long)
{
}

xv::scheduling::Task *create_scheduling_task(xv::scheduling::Execution execution)
{
  auto *page = allocate_process_page();
  return page ? xv::scheduling::construct_task(page, execution) : nullptr;
}

void destroy_scheduling_task(xv::scheduling::Task &task)
{
  xv::scheduling::destroy_task(task);
  free_process_page(&task);
}

bool scheduling_task_retirable(const xv::scheduling::Task &task)
{
  return xv::scheduling::task_inactive(task);
}

void pin_scheduling_task(xv::scheduling::Task &task, int hart)
{
  xv::scheduling::set_task_affinity(task, hart);
}

void *allocate_process_page()
{
  int remaining = budget.load();
  if (remaining == 0)
  {
    return nullptr;
  }
  if (remaining > 0)
  {
    budget.fetch_sub(1);
  }
  auto *page = std::aligned_alloc(4096, 4096);
  if (page)
  {
    ++live_pages;
  }
  return page;
}

void free_process_page(void *page)
{
  --live_pages;
  std::free(page);
}

void initialize_process_objects(unsigned long bytes, unsigned long alignment)
{
  if (!bytes || bytes > 2048 || alignment > 4096)
  {
    std::_Exit(99);
  }
}

void *allocate_process_object()
{
  return allocate_process_page();
}

void free_process_object(void *object)
{
  free_process_page(object);
}

unsigned long allocate_kernel_stack()
{
  return reinterpret_cast<unsigned long>(allocate_process_page());
}

void free_kernel_stack(unsigned long address)
{
  free_process_page(reinterpret_cast<void *>(address));
}

[[noreturn]] void storage_fail(const char *)
{
  std::_Exit(99);
}
} // namespace xv::process::detail

namespace xv::process
{
CpuState *current_cpu()
{
  return &test_cpus[0];
}

CpuState *cpu_at(int index)
{
  return &test_cpus[index];
}
} // namespace xv::process

extern "C" void xv_storage_fail_after(int allocations)
{
  budget.store(allocations);
}

extern "C" int xv_storage_live_pages()
{
  return live_pages.load();
}
