module;
#include "kernel/services/process/boundary/execution.h"
#include "kernel/services/sandbox/boundary/operation.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/core/support/flow.h"
#include "kernel/core/support/param.h"
#include "kernel/core/support/types.h"
#include "kernel/services/process/boundary/signal.h"
#include "kernel/lower/traps/modules/arch/riscv/entry.h"

module xv.trap;
import xv.memory_routes;
import xv.kernel_services;
import xv.vm_types;
import xv.sync;

import xv.arch;

import xv.print;
import :platform;
import xv.routes;
import xv.lower_messages;

namespace xv::trap::detail
{
void account_timer(bool user)
{
  xv::routes::timer_account.from_lower(user);
}

void account_external_interrupt()
{
  xv::routes::external_irq_account.from_lower();
}

alignas(4096) unsigned char entry_stacks[NCPU][16384]{};
unsigned long scheduler_stacks[NCPU]{};
constexpr unsigned StackReservePages = 64;

struct StackReserve
{
  void *pages[StackReservePages]{};
  unsigned count = 0;
};

StackReserve stack_reserves[NCPU];

namespace flow = xv::flow;

struct RefillReserveFlow
{
  struct Context
  {
    StackReserve &reserve;
    void *page = nullptr;
  };

  static bool space(Context &c) noexcept
  {
    return c.reserve.count < StackReservePages;
  }

  static bool allocate(Context &c) noexcept
  {
    c.page = xv::routes::memory_allocate_page.from_lower(0);
    return c.page;
  }

  static void publish(Context &c) noexcept
  {
    c.reserve.pages[c.reserve.count++] = c.page;
  }
  struct Space;
  struct Allocate;
  struct Publish;
  using Graph = flow::graph<
      Space, flow::types<flow::node<Space, flow::noop,
                                    flow::branch<flow::condition<&space>,
                                                 flow::go<Allocate>, flow::stop>>,
                         flow::node<Allocate, flow::noop,
                                    flow::branch<flow::condition<&allocate>,
                                                 flow::go<Publish>, flow::stop>>,
                         flow::node<Publish, flow::action<&publish>, flow::go<Space>>>>;
};

void refill_stack_reserve()
{
  if (xv::routes::process_current_cpu_lock_depth.from_lower())
  {
    return;
  }
  auto &reserve = stack_reserves[xv::routes::process_cpu_id.from_lower()];
  RefillReserveFlow::Context context{reserve};
  (void)RefillReserveFlow::Graph::run<0>(context);
}

void *take_stack_frame()
{
  if (!xv::routes::process_current_cpu_lock_depth.from_lower())
  {
    if (auto *page = xv::routes::memory_allocate_page.from_lower(0))
    {
      return page;
    }
  }
  auto &reserve = stack_reserves[xv::routes::process_cpu_id.from_lower()];
  return reserve.count ? reserve.pages[--reserve.count] : nullptr;
}
#if XV_VM_SELF_TEST
#include "tests/kernel_stack_probe.h"
#endif

static_assert(TrapEvent::SupervisorPrevious == SSTATUS_SPP);
static_assert(TrapEvent::InterruptEnable == SSTATUS_SIE);

TrapEvent snapshot()
{
  return {TrapCause(xv::arch::r_scause()), xv::arch::r_sepc(), xv::arch::r_sstatus(),
          xv::arch::r_stval()};
}

void install_kernel_vector()
{
  auto top =
      reinterpret_cast<unsigned long>(&entry_stacks[xv::routes::process_cpu_id.from_lower()][16384]);
  asm volatile("csrw sscratch, %0" : : "r"(top));
  xv::arch::w_stvec(reinterpret_cast<Word>(kernelvec));
}

bool has_process()
{
  return xv::routes::process_has_current_task.from_lower();
}

void deliver_signals()
{
  xv::routes::process_deliver_signals.from_lower();
}

bool killed()
{
  return xv::routes::process_task_termination_status.from_lower(nullptr) != 0;
}

void request_kill()
{
  xv::routes::process_task_request_kill.from_lower();
}

[[noreturn]] void exit_current(int status)
{
  xv::routes::process_exit_process.from_lower(status);
  __builtin_unreachable();
}

void yield_current()
{
  xv::routes::process_yield.from_lower();
}

bool scheduler_timer_tick()
{
  return xv::routes::scheduler_tick.from_lower();
}

void save_user_pc(Word pc)
{
  xv::routes::process_leave_user_mappings.from_lower();
  xv::routes::process_set_user_pc.from_lower(pc);
}

void advance_user_pc(Word bytes)
{
  xv::routes::process_advance_user_pc.from_lower(bytes);
}

void enable_interrupts()
{
  xv::arch::intr_on();
}

void dispatch_system_call()
{
  xv::lower_messages::system_call.publish();
}

bool dispatch_external_interrupt()
{
  const auto before = xv::routes::scheduler_wake_epoch.from_lower();
  xv::lower_messages::external_interrupt.publish(xv::routes::process_cpu_id.from_lower());
  // UART/TTY locks have been released and the PLIC source completed.
  xv::routes::process_signals.from_lower();
  return xv::routes::scheduler_wake_epoch.from_lower() != before;
}

bool resolve_page_fault(Word address, MemoryAccess access)
{
  const int pid = xv::routes::process_task_id.from_lower();
  if (!xv::routes::sandbox_authorize.from_lower(pid, xv::sandbox_abi::Operation::UserPageFault, 0))
    return false;

  auto fault = access == MemoryAccess::Read ? xv::memory::FaultAccess::Read :
               access == MemoryAccess::Write ? xv::memory::FaultAccess::Write :
                                               xv::memory::FaultAccess::Execute;
  const auto result = xv::routes::vm_handle_fault.from_lower(
      xv::routes::process_memory_from_lower(), address, fault);
  if (result.result == xv::memory::FaultResult::FileBounds)
  {
    (void)xv::routes::process_send_signal.from_lower(pid, SIGBUS);
    return true;
  }
  return result.result == xv::memory::FaultResult::Resolved;
}

void report_user_fault(const TrapEvent &event)
{
  xv::print::printk("usertrap(): unexpected scause 0x%lx pid=%d\n", event.cause.raw(),
                    xv::routes::process_task_id.from_lower());
  xv::print::printk("            sepc=0x%lx stval=0x%lx\n", event.pc, event.value);
}

[[noreturn]] void fatal(const char *message, const TrapEvent &event)
{
  xv::print::printk("scause=0x%lx sepc=0x%lx stval=0x%lx\n", event.cause.raw(),
                    event.pc, event.value);
  xv::print::panic(message);
}

struct UserReturnFlow
{
  struct Context
  {
    Word stack;
    Word pc = 0;
  };

  static void mask(Context &c) noexcept
  {
    xv::arch::intr_off();
    // Syscall/trap subscriptions have unwound. Keep the active call chain plus
    // one page of headroom and release cold interrupt-margin pages below it.
    xv::routes::memory_trim_stack.from_lower(
        c.stack, xv::arch::r_sp() - PGSIZE);
  }

  static void vector(Context &) noexcept
  {
    const auto address = TRAMPOLINE + (reinterpret_cast<Word>(uservec) -
                                       reinterpret_cast<Word>(trampoline));
    xv::arch::w_stvec(address);
  }

  static void frame(Context &c) noexcept
  {
    c.pc = xv::routes::process_prepare_user_return.from_lower({
        xv::arch::r_satp(), c.stack + KSTACK_PAGES * PGSIZE,
        reinterpret_cast<Word>(usertrap), xv::arch::r_tp()});
  }

  static void commit(Context &c) noexcept
  {
    auto status = xv::arch::r_sstatus();
    status &= ~SSTATUS_SPP;
    status |= SSTATUS_SPIE;
    xv::arch::w_sstatus(status);
    xv::arch::w_sepc(c.pc);
  }
  struct Mask;
  struct Vector;
  struct Frame;
  struct Commit;
  using Graph = flow::graph<
      Mask, flow::types<flow::node<Mask, flow::action<&mask>, flow::go<Vector>>,
                        flow::node<Vector, flow::action<&vector>, flow::go<Frame>>,
                        flow::node<Frame, flow::action<&frame>, flow::go<Commit>>,
                        flow::node<Commit, flow::action<&commit>, flow::stop>>>;
};

void prepare_user_return()
{
#if XV_VM_SELF_TEST
  static bool tested = false;
  if (!tested)
  {
    tested = true;
    run_vm_kernel_probe();
  }
#endif
  // Wait while the supervisor vector and entry-stack sscratch are installed.
  // Publishing user translations must precede the final nonblocking return path.
  xv::arch::intr_off();
  xv::routes::process_enter_user_mappings.from_lower();
  UserReturnFlow::Context context{xv::routes::process_current_kernel_stack.from_lower()};
  (void)UserReturnFlow::Graph::run<0>(context);
}

Word user_page_table_token()
{
  return MAKE_SATP(xv::routes::vm_page_table.from_lower(xv::routes::process_memory_from_lower()));
}

void restore_kernel(const TrapEvent &event)
{
  xv::arch::w_sepc(event.pc);
  xv::arch::w_sstatus(event.status);
}

[[noreturn]] void enter_user(Word token)
{
  const auto address = TRAMPOLINE + (reinterpret_cast<Word>(userret) -
                                     reinterpret_cast<Word>(trampoline));
  reinterpret_cast<void (*)(Word, Word)>(address)(
      token, xv::routes::process_task_trap_frame_address.from_lower());
  __builtin_unreachable();
}

int hart_id()
{
  return xv::routes::process_cpu_id.from_lower();
}

bool dispatch_timer_clock()
{
  return xv::routes::timer_interrupt.from_lower();
}

// The accounting counter records total interrupts, irrespective of source.
void account_deadline_interrupt()
{
  xv::routes::external_irq_account.from_lower();
}

void service_timer_devices(bool periodic)
{
  const auto now = xv::arch::r_time();
  xv::routes::process_timer.from_lower(now / 10000);
  if (periodic && hart_id() == 0)
  {
    xv::lower_messages::terminal_timer.publish();
  }
  const auto next = xv::routes::next_process_deadline.from_lower();
  if (next != ~0UL && next <= ~0UL / 10000)
  {
    auto at = next * 10000;
    if (at < now + 10000)
    {
      at = now + 10000;
    }
    if (at < xv::arch::r_stimecmp())
    {
      xv::arch::w_stimecmp(at);
    }
  }
}

struct KernelStackPrepareFlow
{
  struct Context
  {
    unsigned long base, stack, cause, fault;
    xv::memory::FaultResult fault_result = xv::memory::FaultResult::Resolved;
    unsigned long lowest = 0;
    int result = 0;
  };

  static bool within(Context &c) noexcept
  {
    return c.stack >= c.base && c.stack <= c.base + KSTACK_BYTES;
  }

  static void outside(Context &c) noexcept
  {
    if (xv::routes::memory_in_stack_window.from_lower(c.stack))
    {
      xv::print::panic("kernel stack reserve exhausted");
    }
  }

  static bool stack_fault(Context &c) noexcept
  {
    bool page_fault = c.cause == 12 || c.cause == 13 || c.cause == 15;
    bool in_stack = c.fault >= c.base && c.fault < c.base + KSTACK_BYTES;
    bool in_guard = c.fault >= c.base - KSTACK_BYTES && c.fault < c.base;
    return page_fault && (in_stack || in_guard);
  }

  static void resolve(Context &c) noexcept
  {
    auto access = c.cause == 12   ? xv::memory::FaultAccess::Execute
                  : c.cause == 15 ? xv::memory::FaultAccess::Write
                                  : xv::memory::FaultAccess::Read;
    c.fault_result = xv::routes::memory_handle_stack_fault.from_lower(
        c.base, c.stack, c.fault, access);
  }

  static bool resolved(Context &c) noexcept
  {
    return c.fault_result == xv::memory::FaultResult::Resolved;
  }

  // Return directly to the trapped instruction, without registry or refill work.
  static void handled(Context &c) noexcept
  {
    c.result = 1;
  }

  static void diagnose(Context &c) noexcept
  {
    if (c.fault_result == xv::memory::FaultResult::Permission)
    {
      xv::print::panic("kernel stack: protection fault");
    }
    if (c.fault_result == xv::memory::FaultResult::AlreadyMapped)
    {
      xv::print::panic("kernel stack: unexpected mapped-page fault");
    }
    if (c.fault_result == xv::memory::FaultResult::OutsideRegion)
    {
      xv::print::panic("kernel stack: guard overflow");
    }
    if (c.fault_result == xv::memory::FaultResult::OutOfMemory)
    {
      xv::print::panic("kernel stack: emergency frames exhausted");
    }
    xv::print::panic("kernel stack: invalid mapping");
  }

  static bool unlocked(Context &) noexcept
  {
    return !xv::routes::process_current_cpu_lock_depth.from_lower();
  }

  static void margin(Context &c) noexcept
  {
    refill_stack_reserve();
    c.lowest = c.stack > c.base + 32768 ? c.stack - 32768 : c.base;
  }

  // Preserve the mapped-margin fast path: no global stack lock on a hit.
  static bool needs_growth(Context &c) noexcept
  {
    return !xv::routes::memory_stack_margin_mapped.from_lower(c.lowest);
  }

  static void grow(Context &c) noexcept
  {
    xv::routes::memory_grow_stack.from_lower(c.base, c.lowest);
  }
  struct Within;
  struct Fault;
  struct Resolve;
  struct Handled;
  struct Diagnose;
  struct Outside;
  struct Unlocked;
  struct Margin;
  struct Grow;
  using Graph = flow::graph<
      Within,
      flow::types<flow::node<Within, flow::noop,
                             flow::branch<flow::condition<&within>, flow::go<Fault>,
                                          flow::go<Outside>>>,
                  flow::node<Fault, flow::noop,
                             flow::branch<flow::condition<&stack_fault>,
                                          flow::go<Resolve>, flow::go<Unlocked>>>,
                  flow::node<Resolve, flow::action<&resolve>,
                             flow::branch<flow::condition<&resolved>, flow::go<Handled>,
                                          flow::go<Diagnose>>>,
                  flow::node<Handled, flow::action<&handled>, flow::stop>,
                  flow::node<Diagnose, flow::action<&diagnose>, flow::stop>,
                  flow::node<Outside, flow::action<&outside>, flow::stop>,
                  flow::node<Unlocked, flow::noop,
                             flow::branch<flow::condition<&unlocked>, flow::go<Margin>,
                                          flow::stop>>,
                  flow::node<Margin, flow::action<&margin>,
                             flow::branch<flow::condition<&needs_growth>,
                                          flow::go<Grow>, flow::stop>>,
                  flow::node<Grow, flow::action<&grow>, flow::stop>>>;
};

struct SchedulerStackFlow
{
  struct Context
  {
    unsigned long &base;
  };

  static bool exists(Context &c) noexcept
  {
    return c.base != 0;
  }

  static void duplicate(Context &) noexcept
  {
    xv::print::panic("scheduler stack already initialized");
  }

  static void refill(Context &) noexcept
  {
    refill_stack_reserve();
  }

  static bool allocate(Context &c) noexcept
  {
    c.base = xv::routes::memory_allocate_stack.from_lower();
    return c.base != 0;
  }

  static void failed(Context &) noexcept
  {
    xv::print::panic("scheduler stack allocation failed");
  }
  struct Exists;
  struct Duplicate;
  struct Refill;
  struct Allocate;
  struct Failed;
  using Graph = flow::graph<
      Exists,
      flow::types<flow::node<Exists, flow::noop,
                             flow::branch<flow::condition<&exists>, flow::go<Duplicate>,
                                          flow::go<Refill>>>,
                  flow::node<Duplicate, flow::action<&duplicate>, flow::stop>,
                  flow::node<Refill, flow::action<&refill>, flow::go<Allocate>>,
                  flow::node<Allocate, flow::noop,
                             flow::branch<flow::condition<&allocate>, flow::stop,
                                          flow::go<Failed>>>,
                  flow::node<Failed, flow::action<&failed>, flow::stop>>>;
};

} // namespace xv::trap::detail

extern "C" int kernel_stack_prepare(unsigned long stack, unsigned long cause,
                                    unsigned long fault)
{
  auto base = xv::routes::process_current_kernel_stack.from_lower();
  if (!base)
    base = xv::trap::detail::scheduler_stacks[xv::routes::process_cpu_id.from_lower()];
  if (!base)
  {
    return 0;
  }
  xv::trap::detail::KernelStackPrepareFlow::Context context{base, stack, cause, fault};
  (void)xv::trap::detail::KernelStackPrepareFlow::Graph::run<0>(context);
  return context.result;
}

namespace xv::trap
{
unsigned long monotonic_milliseconds()
{
  return xv::arch::r_time() / 10000;
}

void arm_local_timer_earlier(unsigned long milliseconds_from_now)
{
  arm_deadline_earlier(xv::arch::r_time() + milliseconds_from_now * 10000);
}

void arm_deadline_earlier(unsigned long deadline)
{
  if (deadline < xv::arch::r_stimecmp())
  {
    xv::arch::w_stimecmp(deadline);
  }
}

void enable_local_interrupts()
{
  xv::arch::intr_on();
}

unsigned long scheduler_stack_top()
{
  auto &base = detail::scheduler_stacks[xv::routes::process_cpu_id.from_lower()];
  detail::SchedulerStackFlow::Context context{base};
  (void)detail::SchedulerStackFlow::Graph::run<0>(context);
  return base + KSTACK_BYTES;
}
} // namespace xv::trap

namespace xv::trap
{
unsigned long user_frame_address()
{
  return xv::routes::process_task_trap_frame_address.from_lower();
}
}
