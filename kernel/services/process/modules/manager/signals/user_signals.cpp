module;
#include "kernel/services/process/boundary/signal_abi.h"
#include "kernel/core/support/flow.h"
#include "kernel/io/syscall_policy.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/memory/layout/memlayout.h"

module xv.process:manager.signals.user_signals;
import :signals;
import :arch;
import :lifecycle;
import :manager;
import :manager.records;
import xv.vm_types;
import xv.memory_routes;
import xv.runtime;

namespace xv::process
{
namespace
{
// Only user registers cross the ABI. No kernel stack, SATP, hart ID or status CSR.
struct alignas(16) SignalFrame
{
  unsigned long magic;
  unsigned long mask;
  unsigned long pc;
  unsigned long registers[31]; // TrapFrame::ra through t6, in trampoline order
};

constexpr unsigned long FrameMagic = 0x5856534947465231UL;
static_assert(sizeof(SignalFrame) == 272);
static_assert(sizeof(TrapFrame) - __builtin_offsetof(TrapFrame, ra) == 31 * 8);

bool
executable(const AddressSpace &memory, unsigned long address) {
  if (address & 1)
  {
    return false;
  }
  auto outcome = xv::routes::vm_handle_fault.send(const_cast<AddressSpace &>(memory),
      address, xv::memory::FaultAccess::Execute);
  return outcome.result == xv::memory::FaultResult::Resolved ||
         outcome.result == xv::memory::FaultResult::AlreadyMapped;
}
} // namespace

namespace flow = xv::flow;

struct internal::SignalOperations::SignalActionFlow
{
  struct Context
  {
    Process &owner;
    int signal;
    unsigned long address, old, restorer;
    sigaction &value;
    PendingSignals::Action previous{};
    unsigned long generation = 0;
    bool valid = false;
    int result = -1;
  };

  static bool
  input(Context &c) noexcept {
    return c.address != 0;
  }

  static void
  read(Context &c) noexcept {
    c.valid = xv::routes::vm_copy_in.send(internal::address_space(c.owner), &c.value, c.address, sizeof(c.value)) >= 0 &&
              !(c.value.sa_mask & ~PendingSignals::SupportedMask) &&
              !(c.value.sa_flags & ~(SA_NODEFER | SA_RESETHAND | SA_RESTART));
  }

  static bool
  valid(Context &c) noexcept {
    return c.valid;
  }

  static bool
  executable_handler(Context &c) noexcept {
    auto handler = reinterpret_cast<unsigned long>(c.value.sa_handler);
    return handler <= SIGNAL_IGNORE || (executable(internal::address_space(c.owner), handler) &&
                                        executable(internal::address_space(c.owner), c.restorer));
  }

  static void
  previous(Context &c) noexcept {
    c.previous = SignalStateManager::of(c.owner).pending_signals_.action(c.signal, &c.generation);
  }

  static bool
  copy_previous(Context &c) noexcept {
    sigaction result{reinterpret_cast<sighandler_t>(c.previous.handler),
                     c.previous.mask, c.previous.flags};
    return !c.old || xv::routes::vm_copy_out.send(internal::address_space(c.owner), c.old, &result, sizeof(result)) >= 0;
  }

  static bool
  install(Context &c) noexcept {
    return SignalStateManager::of(c.owner).pending_signals_.set_action_if(
        c.signal,
        {reinterpret_cast<unsigned long>(c.value.sa_handler), c.value.sa_mask,
         c.value.sa_flags, c.restorer},
        c.generation);
  }

  static void
  success(Context &c) noexcept {
    c.result = 0;
  }
  struct Input;
  struct Read;
  struct Executable;
  struct Previous;
  struct InstallCheck;
  struct Install;
  struct Success;
  using Graph = flow::graph<
      Input,
      flow::types<flow::node<Input, flow::noop,
                             flow::branch<flow::condition<&input>, flow::go<Read>,
                                          flow::go<Previous>>>,
                  flow::node<Read, flow::action<&read>,
                             flow::branch<flow::condition<&valid>, flow::go<Executable>,
                                          flow::stop>>,
                  flow::node<Executable, flow::noop,
                             flow::branch<flow::condition<&executable_handler>,
                                          flow::go<Previous>, flow::stop>>,
                  flow::node<Previous, flow::action<&previous>,
                             flow::branch<flow::condition<&copy_previous>,
                                          flow::go<InstallCheck>, flow::stop>>,
                  flow::node<InstallCheck, flow::noop,
                             flow::branch<flow::condition<&input>, flow::go<Install>,
                                          flow::go<Success>>>,
                  flow::node<Install, flow::noop,
                             flow::branch<flow::condition<&install>, flow::go<Success>,
                                          flow::go<Previous>>>,
                  flow::node<Success, flow::action<&success>, flow::stop>>>;
};

struct internal::SignalOperations::SignalMaskFlow
{
  struct Context
  {
    Process &owner;
    int how;
    unsigned long address, old;
    unsigned value = 0, previous = 0;
    bool valid = false;
    int result = -1;
  };

  static bool
  input(Context &c) noexcept {
    return c.address != 0;
  }

  static void
  read(Context &c) noexcept {
    c.valid = xv::routes::vm_copy_in.send(internal::address_space(c.owner), &c.value, c.address, sizeof(c.value)) >= 0 &&
              !(c.value & ~PendingSignals::SupportedMask) &&
              (c.how == SIG_BLOCK || c.how == SIG_UNBLOCK || c.how == SIG_SETMASK);
  }

  static bool
  valid(Context &c) noexcept {
    return c.valid;
  }

  static void
  previous(Context &c) noexcept {
    c.previous = SignalStateManager::of(c.owner).pending_signals_.mask();
  }

  static bool
  copy_previous(Context &c) noexcept {
    return !c.old ||
           xv::routes::vm_copy_out.send(internal::address_space(c.owner), c.old, &c.previous, sizeof(c.previous)) >= 0;
  }

  static void
  install(Context &c) noexcept {
    xv::sync::ScopedLock guard(c.owner.lock);
    SignalStateManager::of(c.owner).pending_signals_.set_mask(c.how == SIG_BLOCK     ? c.previous | c.value
                                      : c.how == SIG_UNBLOCK ? c.previous & ~c.value
                                                             : c.value);
  }

  static void
  success(Context &c) noexcept {
    c.result = 0;
  }
  struct Input;
  struct Read;
  struct Previous;
  struct InstallCheck;
  struct Install;
  struct Success;
  using Graph = flow::graph<
      Input, flow::types<flow::node<Input, flow::noop,
                                    flow::branch<flow::condition<&input>,
                                                 flow::go<Read>, flow::go<Previous>>>,
                         flow::node<Read, flow::action<&read>,
                                    flow::branch<flow::condition<&valid>,
                                                 flow::go<Previous>, flow::stop>>,
                         flow::node<Previous, flow::action<&previous>,
                                    flow::branch<flow::condition<&copy_previous>,
                                                 flow::go<InstallCheck>, flow::stop>>,
                         flow::node<InstallCheck, flow::noop,
                                    flow::branch<flow::condition<&input>,
                                                 flow::go<Install>, flow::go<Success>>>,
                         flow::node<Install, flow::action<&install>, flow::go<Success>>,
                         flow::node<Success, flow::action<&success>, flow::stop>>>;
};

struct internal::SignalOperations::SignalSuspendFlow
{
  struct Context
  {
    Process &owner;
    unsigned long address;
    unsigned value = 0;
    bool valid = false;
    int result = -1;
  };

  static void
  read(Context &c) noexcept {
    c.valid = xv::routes::vm_copy_in.send(internal::address_space(c.owner), &c.value, c.address, sizeof(c.value)) >= 0 &&
              !(c.value & ~PendingSignals::SupportedMask);
  }

  static bool
  valid(Context &c) noexcept {
    return c.valid;
  }

  static void
  install(Context &c) noexcept {
    xv::sync::ScopedLock guard(c.owner.lock);
    if (!SignalStateManager::of(c.owner).suspended_mask_)
    {
      SignalStateManager::of(c.owner).suspend_mask_ = SignalStateManager::of(c.owner).pending_signals_.mask();
    }
    SignalStateManager::of(c.owner).suspended_mask_ = true;
    SignalStateManager::of(c.owner).suspend_restarted_ = false;
    SignalStateManager::of(c.owner).pending_signals_.set_mask(c.value);
  }

  static bool
  killed(Context &c) noexcept {
    return c.owner.is_killed();
  }

  static void
  interrupted(Context &c) noexcept {
    c.result = SignalStateManager::of(c.owner).pending_signals_.caught_signal() ? -EINTR : -1;
  }

  static void
  wait(Context &c) noexcept {
    internal::prepare_wait(&SignalStateManager::of(c.owner).suspend_mask_, true);
    internal::sleep_current();
  }
  struct Read;
  struct Install;
  struct Wait;
  struct Interrupted;
  using Graph = flow::graph<
      Read,
      flow::types<flow::node<Read, flow::action<&read>,
                             flow::branch<flow::condition<&valid>, flow::go<Install>,
                                          flow::stop>>,
                  flow::node<Install, flow::action<&install>,
                             flow::branch<flow::condition<&killed>,
                                          flow::go<Interrupted>, flow::go<Wait>>>,
                  flow::node<Wait, flow::action<&wait>,
                             flow::branch<flow::condition<&killed>,
                                          flow::go<Interrupted>, flow::go<Wait>>>,
                  flow::node<Interrupted, flow::action<&interrupted>, flow::stop>>>;
};

struct internal::SignalOperations::EnterSignalFlow
{
  struct Context
  {
    Process &owner;
    int signal;
    const PendingSignals::Action &action;
    SignalFrame &frame;
    unsigned long stack = 0;
    bool copied = false, result = false;
  };

  static bool
  valid(Context &c) noexcept {
    // The interrupted stack may be a valid mmap region above the ordinary
    // heap. Frame copy_out below checks actual user mappings and permissions.
    return SignalStateManager::of(c.owner).signal_depth_ != 16 &&
           executable(internal::address_space(c.owner), c.action.handler) &&
           executable(internal::address_space(c.owner), c.action.restorer) &&
           ExecutionStateManager::of(c.owner).trapframe->sp <= MAXVA &&
           ExecutionStateManager::of(c.owner).trapframe->sp >= sizeof(SignalFrame);
  }

  static void
  frame(Context &c) noexcept {
    c.stack = (ExecutionStateManager::of(c.owner).trapframe->sp - sizeof(SignalFrame)) & ~15UL;
    c.frame = {};
    c.frame.magic = FrameMagic;
    c.frame.mask = SignalStateManager::of(c.owner).suspended_mask_ ? SignalStateManager::of(c.owner).suspend_mask_
                                           : SignalStateManager::of(c.owner).pending_signals_.mask();
    c.frame.pc = ExecutionStateManager::of(c.owner).trapframe->epc;
    xv::runtime::move(c.frame.registers, &ExecutionStateManager::of(c.owner).trapframe->ra,
                      sizeof(c.frame.registers));
    if (SignalStateManager::of(c.owner).suspended_mask_ && SignalStateManager::of(c.owner).suspend_restarted_)
    {
      c.frame.pc += 4;
      c.frame.registers[9] = -EINTR;
    }
  }

  static void
  copy(Context &c) noexcept {
    c.copied = xv::routes::vm_copy_out.send(internal::address_space(c.owner), c.stack, &c.frame, sizeof(c.frame)) >= 0;
  }

  static bool
  copied(Context &c) noexcept {
    return c.copied;
  }

  static void
  consume(Context &c) noexcept {
    xv::sync::ScopedLock guard(c.owner.lock);
    unsigned mask = SignalStateManager::of(c.owner).pending_signals_.mask() | c.action.mask;
    if (!(c.action.flags & SA_NODEFER))
    {
      mask |= 1U << c.signal;
    }
    SignalStateManager::of(c.owner).pending_signals_.set_mask(mask);
    SignalStateManager::of(c.owner).suspended_mask_ = false;
    SignalStateManager::of(c.owner).suspend_restarted_ = false;
    SignalStateManager::of(c.owner).signal_frames_[SignalStateManager::of(c.owner).signal_depth_++] = c.stack;
  }

  static void
  publish(Context &c) noexcept {
    ExecutionStateManager::of(c.owner).trapframe->sp = c.stack;
    ExecutionStateManager::of(c.owner).trapframe->epc = c.action.handler;
    ExecutionStateManager::of(c.owner).trapframe->ra = c.action.restorer;
    ExecutionStateManager::of(c.owner).trapframe->a0 = c.signal;
    c.result = true;
  }
  struct Valid;
  struct Frame;
  struct Copy;
  struct Consume;
  struct Publish;
  using Graph = flow::graph<
      Valid, flow::types<flow::node<Valid, flow::noop,
                                    flow::branch<flow::condition<&valid>,
                                                 flow::go<Frame>, flow::stop>>,
                         flow::node<Frame, flow::action<&frame>, flow::go<Copy>>,
                         flow::node<Copy, flow::action<&copy>,
                                    flow::branch<flow::condition<&copied>,
                                                 flow::go<Consume>, flow::stop>>,
                         flow::node<Consume, flow::action<&consume>, flow::go<Publish>>,
                         flow::node<Publish, flow::action<&publish>, flow::stop>>>;
};

struct internal::SignalOperations::ReturnSignalFlow
{
  struct Context
  {
    Process &owner;
    SignalFrame &frame;
    unsigned long stack, result = ~0UL;
  };

  static bool
  valid(Context &c) noexcept {
    return ExecutionStateManager::of(c.owner).trapframe->sp == c.stack &&
           xv::routes::vm_copy_in.send(internal::address_space(c.owner), &c.frame, c.stack, sizeof(c.frame)) >= 0 &&
           c.frame.magic == FrameMagic && executable(internal::address_space(c.owner), c.frame.pc) &&
           !(c.frame.registers[1] & 15) && c.frame.registers[1] <= MAXVA &&
           !(c.frame.mask & ~static_cast<unsigned long>(PendingSignals::SupportedMask));
  }

  static void
  restore_mask(Context &c) noexcept {
    xv::sync::ScopedLock guard(c.owner.lock);
    --SignalStateManager::of(c.owner).signal_depth_;
    SignalStateManager::of(c.owner).pending_signals_.set_mask(c.frame.mask);
  }

  static void
  restore_registers(Context &c) noexcept {
    ExecutionStateManager::of(c.owner).trapframe->epc = c.frame.pc;
    xv::runtime::move(&ExecutionStateManager::of(c.owner).trapframe->ra, c.frame.registers,
                      sizeof(c.frame.registers));
    c.result = ExecutionStateManager::of(c.owner).trapframe->a0;
  }
  struct Valid;
  struct Mask;
  struct Registers;
  using Graph = flow::graph<
      Valid,
      flow::types<
          flow::node<Valid, flow::noop,
                     flow::branch<flow::condition<&valid>, flow::go<Mask>, flow::stop>>,
          flow::node<Mask, flow::action<&restore_mask>, flow::go<Registers>>,
          flow::node<Registers, flow::action<&restore_registers>, flow::stop>>>;
};

int
internal::SignalOperations::action(Process &process, int signal, unsigned long address, unsigned long old, unsigned long restorer) {
  if (!supported_signal(signal) || signal == SIGKILL || signal == SIGSTOP)
  {
    return -1;
  }
  sigaction value{};
  SignalActionFlow::Context context{process, signal, address, old, restorer, value};
  (void)SignalActionFlow::Graph::run<0>(context);
  return context.result;
}

int
internal::SignalOperations::mask(Process &process, int how, unsigned long address, unsigned long old) {
  SignalMaskFlow::Context context{process, how, address, old};
  (void)SignalMaskFlow::Graph::run<0>(context);
  return context.result;
}

int
internal::SignalOperations::pending(Process &process, unsigned long address) {
  auto value = (SignalStateManager::of(process).pending_signals_.pending() | SignalStateManager::of(process).pending_signals_.process_pending()) &
               SignalStateManager::of(process).pending_signals_.mask();
  return xv::routes::vm_copy_out.send(address_space(process), address, &value, sizeof(value));
}

int
internal::SignalOperations::suspend(Process &process, unsigned long address) {
  SignalSuspendFlow::Context context{process, address};
  (void)SignalSuspendFlow::Graph::run<0>(context);
  return context.result;
}

bool
internal::SignalOperations::enter_handler(Process &process) {
  int signal = 0;
  PendingSignals::Action action;
  if (!SignalStateManager::of(process).pending_signals_.take_handler(signal, action))
  {
    return true;
  }
  SignalFrame frame;
  EnterSignalFlow::Context context{process, signal, action, frame};
  (void)EnterSignalFlow::Graph::run<0>(context);
  return context.result;
}

unsigned long
internal::SignalOperations::return_from_handler(Process &process) {
  if (!SignalStateManager::of(process).signal_depth_)
  {
    return -1;
  }
  SignalFrame frame{};
  const auto stack = SignalStateManager::of(process).signal_frames_[SignalStateManager::of(process).signal_depth_ - 1];
  ReturnSignalFlow::Context context{process, frame, stack};
  (void)ReturnSignalFlow::Graph::run<0>(context);
  return context.result;
}

void
internal::SignalOperations::begin_system_call(Process &process) {
  SignalStateManager::of(process).syscall_interrupted_ = false;
}

long
internal::SignalOperations::finish_system_call(Process &process, unsigned flags, unsigned long argument, long result) {
  clear_file_pins(process);
  if ((flags & xv::syscall::ResumeSignalSuspend) && result == -1 && stop_requested(process))
  {
    SignalStateManager::of(process).suspend_restarted_ = true;
    return result;
  }
  const bool restartable = flags & xv::syscall::RestartOnSignal;
  int signal = SignalStateManager::of(process).pending_signals_.caught_signal();
  if ((result == -1 || result == -EINTR) && restartable && !signal && stop_requested(process))
  {
    // A default stop is temporary: a blocked operation resumes after CONT.
    // Positive partial results are returned normally and must never be replayed.
    ExecutionStateManager::of(process).trapframe->epc -= 4;
    return argument;
  }
  if ((result != -1 && result != -EINTR) || !SignalStateManager::of(process).syscall_interrupted_ || !signal)
  {
    return result;
  }
  if (restartable && (SignalStateManager::of(process).pending_signals_.action(signal).flags & SA_RESTART))
  {
    ExecutionStateManager::of(process).trapframe->epc -= 4;
    return argument;
  }
  return -EINTR;
}
} // namespace xv::process
