// Included by the memory service in private diagnostic kernels.
#if XV_VM_SELF_TEST == 7
#include "tests/slab_kernel_probe.h"
#endif

void run_memory_probe(unsigned long base)
{
#if XV_VM_SELF_TEST == 7
  slab_kernel_probe(base);
#elif XV_VM_SELF_TEST == 8
  (void)base;
  // Isolate fixture accounting from timer-driven growth of the probe's stack.
  bool interrupts = xv::arch::intr_get();
  xv::arch::intr_off();
  auto &table = xv::memory::kernel_page_table();
  auto initial = xv::routes::memory_free_pages.send();
  auto fixture = table.allocate_process_stack();
  if (!fixture) xv::print::panic("kernel stack trim: allocation failed");
  auto warm = xv::routes::memory_free_pages.send();
  auto top = fixture + KSTACK_BYTES;
  if (!table.grow_process_stack(fixture, top - 24 * PGSIZE))
    xv::print::panic("kernel stack trim: growth failed");
  for (unsigned i = 1; i <= 24; ++i)
    *reinterpret_cast<volatile unsigned long *>(top - i * PGSIZE) = i;
  if (table.trim_process_stack(fixture, top - 12 * PGSIZE) != 12)
    xv::print::panic("kernel stack trim: active suffix not retained");
  for (unsigned i = 1; i <= 12; ++i)
    if (*reinterpret_cast<volatile unsigned long *>(top - i * PGSIZE) != i)
      xv::print::panic("kernel stack trim: retained data changed");
  if (table.trim_process_stack(fixture, top - PGSIZE) != 12 - KSTACK_INITIAL_PAGES ||
      xv::routes::memory_free_pages.send() != warm ||
      table.trim_process_stack(fixture, top - PGSIZE) != 0 ||
      table.trim_process_stack(fixture + 1, top - PGSIZE) != 0 ||
      table.trim_process_stack(fixture, fixture - 1) != 0 ||
      table.trim_process_stack(fixture, top) != 0 ||
      table.trim_process_stack(fixture - KSTACK_BYTES, top - PGSIZE) != 0)
    xv::print::panic("kernel stack trim: retained suffix or ownership failed");
  xv::memory::VirtualRegion region;
  if (!table.region(fixture, region) ||
      region.kind != xv::memory::RegionKind::KernelStack ||
      !table.region(fixture - 1, region) ||
      region.kind != xv::memory::RegionKind::Guard ||
      !table.grow_process_stack(fixture, top - 24 * PGSIZE) ||
      table.trim_process_stack(fixture, top - PGSIZE) != 24 - KSTACK_INITIAL_PAGES ||
      xv::routes::memory_free_pages.send() != warm)
    xv::print::panic("kernel stack trim: reservation or regrowth failed");
  table.free_process_stack(fixture);
  if (xv::routes::memory_free_pages.send() != initial)
    xv::print::panic("kernel stack trim: frame leak");
  if (interrupts) xv::arch::intr_on();
  xv::print::printk("kernel stack trim: release, regrowth and ownership OK\n");
#elif XV_VM_SELF_TEST == 6
  (void)base;
  auto &table = xv::memory::kernel_page_table();
  auto fixture = table.allocate_process_stack();
  if (!fixture)
  {
    xv::print::panic("kernel virtual pool: OOM fixture failed");
  }
  table.free_process_stack(fixture);
  auto initial = xv::routes::memory_free_pages.send();
  void *held = nullptr;
  while (auto *page = xv::routes::memory_allocate_page.send(0))
  {
    *static_cast<void **>(page) = held;
    held = page;
  }
  for (unsigned budget = 0; budget <= 12; ++budget)
  {
    if (budget && held)
    {
      auto *page = held;
      held = *static_cast<void **>(page);
      xv::routes::memory_free_page.send(page, 0);
    }
    auto available = xv::routes::memory_free_pages.send();
    auto address = table.allocate_process_stack();
    if ((budget < KSTACK_INITIAL_PAGES + KSTACK_BYTES / (512 * PGSIZE)) ==
        bool(address))
    {
      xv::print::panic("kernel virtual pool: unexpected allocation budget");
    }
    if (address)
    {
      if (address != fixture)
      {
        xv::print::panic("kernel virtual pool: rollback lost range");
      }
      table.free_process_stack(address);
    }
    else
    {
      xv::memory::VirtualRegion region;
      if (table.region(fixture, region) || table.region(fixture - 1, region))
      {
        xv::print::panic("kernel virtual pool: rollback retained regions");
      }
    }
    if (xv::routes::memory_free_pages.send() != available)
    {
      xv::print::panic("kernel virtual pool: OOM rollback leaked frames");
    }
  }
  while (held)
  {
    auto *page = held;
    held = *static_cast<void **>(page);
    xv::routes::memory_free_page.send(page, 0);
  }
  if (xv::routes::memory_free_pages.send() != initial)
  {
    xv::print::panic("kernel virtual pool: OOM fixture leaked frames");
  }
  if (table.allocate_process_stack() != fixture)
  {
    xv::print::panic("kernel virtual pool: OOM recovery lost range");
  }
  table.free_process_stack(fixture);
  xv::print::printk("kernel virtual pool: OOM rollback and recovery OK\n");
#elif XV_VM_SELF_TEST == 5
  static unsigned long addresses[1000];
  auto &table = xv::memory::kernel_page_table();
  // Stabilize the running probe's own stack/margin before measuring resources
  // belonging to the 1000 independent test stacks.
  if (!table.grow_process_stack(base, base + KSTACK_BYTES - 32 * PGSIZE))
  {
    xv::print::panic("kernel virtual pool: probe stack preparation failed");
  }
  auto initial = xv::routes::memory_free_pages.send();
  for (auto &address : addresses)
  {
    address = table.allocate_process_stack();
    if (!address)
    {
      xv::print::panic("kernel virtual pool: 1000 stack allocation failed");
    }
    xv::memory::VirtualRegion region;
    if (!table.region(address, region) ||
        region.kind != xv::memory::RegionKind::KernelStack ||
        !table.region(address - 1, region) ||
        region.kind != xv::memory::RegionKind::Guard)
    {
      xv::print::panic("kernel virtual pool: region mismatch");
    }
  }
  for (unsigned i = 0; i < 1000; i += 2)
  {
    table.free_process_stack(addresses[i]);
  }
  if (table.handle_stack_fault(addresses[0], addresses[0] + KSTACK_BYTES, addresses[0],
                               xv::memory::FaultAccess::Write,
                               [] { return xv::routes::trap_take_stack_frame.send(); }) !=
      xv::memory::FaultResult::OutsideRegion)
  {
    xv::print::panic("kernel virtual pool: freed stack remained published");
  }
  for (unsigned i = 0; i < 1000; i += 2)
  {
    if (table.allocate_process_stack() != addresses[i])
    {
      xv::print::panic("kernel virtual pool: fragmented range not reused");
    }
  }
  for (auto address : addresses)
  {
    table.free_process_stack(address);
  }
  auto warm = xv::routes::memory_free_pages.send();
  if (warm != initial)
  {
    xv::print::printk("kernel virtual pool: free pages %lu -> %lu\n", initial, warm);
    xv::print::panic("kernel virtual pool: empty metadata or directory retained");
  }
  // A second complete cycle must reuse ranges and reclaim all extra metadata.
  for (auto &address : addresses)
  {
    address = table.allocate_process_stack();
    if (!address)
    {
      xv::print::panic("kernel virtual pool: repeat allocation failed");
    }
  }
  for (auto address : addresses)
  {
    table.free_process_stack(address);
  }
  if (xv::routes::memory_free_pages.send() != warm)
  {
    xv::print::panic("kernel virtual pool: stack resource leak");
  }
  xv::print::printk("kernel virtual pool: 1000 stacks, fragmentation and reuse OK\n");
#elif XV_VM_SELF_TEST == 2
  auto *entry =
      xv::memory::walk_entry(static_cast<xv::memory::PageTable>(const_cast<void *>(
                                 xv::memory::kernel_page_table().root())),
                             base + KSTACK_BYTES - PGSIZE, 0);
  *entry &= ~PTE_W;
  xv::arch::sfence_vma();
#endif
}
