// Included only in private XV_VM_SELF_TEST diagnostic kernels.
__attribute__((noinline)) unsigned long stack_probe(unsigned depth)
{
  volatile unsigned char page[4096];
  for (unsigned i = 0; i < sizeof(page); ++i)
  {
    page[i] = depth;
  }
  page[4095] = depth + 1;
  auto next = depth ? stack_probe(depth - 1) : 0;
  return next + page[0] + page[4095];
}

void run_vm_kernel_probe()
{
  auto base = xv::routes::process_task_kernel_stack.from_lower();
#if XV_VM_SELF_TEST == 2
  xv::routes::memory_stack_probe.from_lower(base);
  *reinterpret_cast<volatile char *>(base + KSTACK_BYTES - PGSIZE) = 0;
#elif XV_VM_SELF_TEST >= 5
  xv::routes::memory_stack_probe.from_lower(base);
#elif XV_VM_SELF_TEST == 4
  *reinterpret_cast<volatile char *>(base - 8) = 0;
#else
  (void)base;
  xv::sync::SpinLock lock;
  lock.init("VM locked stack probe");
  lock.acquire();
  auto &reserve = stack_reserves[xv::routes::process_cpu_id.from_lower()];
  auto before = __atomic_load_n(&reserve.count, __ATOMIC_ACQUIRE);
  auto checksum = stack_probe(XV_VM_SELF_TEST == 3 ? 200 : 48);
  auto after = __atomic_load_n(&reserve.count, __ATOMIC_ACQUIRE);
  lock.release();
  xv::print::printk("stack probe checksum=%lu reserve=%u->%u\n", checksum, before,
                    after);
  if (checksum != 2401 || after >= before)
  {
    xv::print::panic("VM locked stack probe failed");
  }
  xv::print::printk("kernel stack locked growth: OK\n");
#endif
}
