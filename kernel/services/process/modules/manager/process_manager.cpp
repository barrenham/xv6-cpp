module;
#include "kernel/services/process/boundary/status.h"
#include "kernel/routing/boundary/contracts/bound_request.h"
#include "kernel/routing/boundary/kernel_work.h"
#include "kernel/io/filesystem_types.h"

#include "kernel/core/support/types.h"
#include "kernel/services/process/boundary/signal.h"
#include "kernel/core/support/placement_new.hpp"
#include "kernel/core/support/flow.h"
#include "kernel/core/support/param.h"
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/core/arch/riscv/register_constants.h"

module xv.process:manager.internal.process_manager;
import :manager.records;
import :manager;
import :signals;
import :manager.wait.records;
import :manager.groups.membership;
import :exec;
import :arch;
import :credentials;
import :lifecycle;
import xv.memory_routes;
import xv.kernel_services;
import xv.routes;

import xv.print;

import xv.runtime;


import :manager.internal.coordinator;

namespace xv::process
{

namespace flow = xv::flow;

struct ProcessManager::AllocateFlow
{
  struct Context
  {
    ProcessManager &owner;
    ImageKind kind;
    Process *process = nullptr, *result = nullptr;
    bool ready = false;
  };

  static void
  descriptor(Context &c) noexcept {
    const auto pid = c.owner.allocate_pid();
    c.process = pid ? c.owner.store_.allocate(pid) : nullptr;
  }

  static bool
  allocated(Context &c) noexcept {
    return c.process != nullptr;
  }

  static bool
  thread_only(Context &c) noexcept {
    return c.kind == ImageKind::Thread;
  }

  static void
  group_resources(Context &c) noexcept {
    static_assert(sizeof(ProcessResources) <= 2048);
    auto *storage = xv::routes::memory_allocate_object.send(sizeof(ProcessResources), alignof(ProcessResources));
    if (!storage)
    {
      return;
    }
    ThreadStateManager::of(*c.process).resources_ = new (storage) ProcessResources{};
    ThreadStateManager::of(*c.process).resources_->group_pid = c.process->pid;
    ThreadStateManager::of(*c.process).resources_->leader = c.process;
    ThreadStateManager::of(*c.process).resources_->threads[0] = c.process;
    ThreadStateManager::of(*c.process).resources_->memory = xv::routes::memory_create_address_space.send();
    if (!ThreadStateManager::of(*c.process).resources_->memory)
    {
      return;
    }
    ThreadStateManager::of(*c.process).resources_->files = xv::routes::fs_create_process_files.send();
  }

  static bool
  has_group_resources(Context &c) noexcept {
    return ThreadStateManager::of(*c.process).resources_ && ThreadStateManager::of(*c.process).resources_->files;
  }

  static void
  trapframe(Context &c) noexcept {
    TaskFilesManager::of(*c.process).file_pins_ = xv::routes::fs_create_fd_pins.send();
    if (!TaskFilesManager::of(*c.process).file_pins_)
    {
      return;
    }
    ExecutionStateManager::of(*c.process).trapframe = static_cast<TrapFrame *>(xv::routes::memory_allocate_page.send(0));
  }

  static bool
  has_trapframe(Context &c) noexcept {
    return ExecutionStateManager::of(*c.process).trapframe != nullptr;
  }
#ifdef LAB_PGTBL
  static void
  user_syscall(Context &c) noexcept {
    ThreadStateManager::of(*c.process).resources_->user_info = xv::routes::memory_allocate_page.send(0);
    if (ThreadStateManager::of(*c.process).resources_->user_info)
    {
      xv::runtime::fill(ThreadStateManager::of(*c.process).resources_->user_info, 0, PGSIZE);
      static_cast<struct usyscall *>(ThreadStateManager::of(*c.process).resources_->user_info)->pid =
          c.process->pid;
    }
  }

  static bool
  has_user_syscall(Context &c) noexcept {
    return ThreadStateManager::of(*c.process).resources_->user_info != nullptr;
  }
#endif
  static void
  image(Context &c) noexcept {
    c.ready = c.process->create_image(internal::address_space(*c.process), c.kind == ImageKind::Process);
  }

  static bool
  ready(Context &c) noexcept {
    return c.ready;
  }

  static void
  prepare_return(Context &c) noexcept {
    xv::runtime::fill(&ExecutionStateManager::of(*c.process).context, 0, sizeof(ExecutionStateManager::of(*c.process).context));
    ExecutionStateManager::of(*c.process).cpu_ticks_ = ExecutionStateManager::of(*c.process).cpu_started_ = 0;
    ExecutionStateManager::of(*c.process).context.ra = reinterpret_cast<uint64>(first_return);
    ExecutionStateManager::of(*c.process).context.sp = ExecutionStateManager::of(*c.process).kstack + KSTACK_PAGES * PGSIZE;
    c.result = c.process;
  }

  static void
  rollback(Context &c) noexcept {
    c.owner.reap(c.process);
  }
  struct Descriptor;
  struct SelectResources;
  struct GroupResources;
  struct Trapframe;
  struct SelectImage;
  struct UserSyscall;
  struct Image;
  struct Prepare;
  struct Rollback;
#ifdef LAB_PGTBL
  using AfterTrapframe = flow::go<UserSyscall>;
#else
  using AfterTrapframe = flow::go<Image>;
#endif
  using Graph = flow::graph<
      Descriptor,
      flow::types<flow::node<Descriptor, flow::action<&descriptor>,
                             flow::branch<flow::condition<&allocated>,
                                          flow::go<SelectResources>, flow::stop>>,
                  flow::node<SelectResources, flow::noop,
                             flow::branch<flow::condition<&thread_only>,
                                          flow::go<Trapframe>, flow::go<GroupResources>>>,
                  flow::node<GroupResources, flow::action<&group_resources>,
                             flow::branch<flow::condition<&has_group_resources>,
                                          flow::go<Trapframe>, flow::go<Rollback>>>,
                  flow::node<Trapframe, flow::action<&trapframe>,
                             flow::branch<flow::condition<&has_trapframe>,
                                          flow::go<SelectImage>, flow::go<Rollback>>>,
                  flow::node<SelectImage, flow::noop,
                             flow::branch<flow::condition<&thread_only>,
                                          flow::go<Prepare>, AfterTrapframe>>,
#ifdef LAB_PGTBL
                  flow::node<UserSyscall, flow::action<&user_syscall>,
                             flow::branch<flow::condition<&has_user_syscall>,
                                          flow::go<Image>, flow::go<Rollback>>>,
#endif
                  flow::node<Image, flow::action<&image>,
                             flow::branch<flow::condition<&ready>, flow::go<Prepare>,
                                          flow::go<Rollback>>>,
                  flow::node<Prepare, flow::action<&prepare_return>, flow::stop>,
                  flow::node<Rollback, flow::action<&rollback>, flow::stop>>>;
};

struct ProcessManager::ReapFlow
{
  struct Context
  {
    ProcessManager &owner;
    Process *process;
  };

  static void
  group(Context &c) noexcept {
    c.owner.groups_.release(MembershipManager::of(*c.process));
  }

  static bool
  has_trapframe(Context &c) noexcept {
    return ExecutionStateManager::of(*c.process).trapframe != nullptr;
  }

  static void
  free_trapframe(Context &c) noexcept {
    xv::routes::memory_free_page.send(ExecutionStateManager::of(*c.process).trapframe, 0);
  }

  static void
  image(Context &c) noexcept {
    ExecutionStateManager::of(*c.process).trapframe = nullptr;
    xv::routes::fs_destroy_fd_pins.send(TaskFilesManager::of(*c.process).file_pins_);
    TaskFilesManager::of(*c.process).file_pins_ = nullptr;
    if (auto *resources = ThreadStateManager::of(*c.process).resources_)
    {
      auto slot = ThreadStateManager::of(*c.process).thread_slot_;
      if (resources->threads[slot] == c.process)
      {
        resources->threads[slot] = nullptr;
      }
      resources->slots &= ~(1U << slot);
      if (!__atomic_sub_fetch(&resources->references, 1U, __ATOMIC_ACQ_REL))
      {
        xv::routes::sandbox_detach.send(resources->group_pid);
        xv::routes::memory_destroy_address_space.send(resources->memory);
        if (resources->user_info)
        {
          xv::routes::memory_free_page.send(resources->user_info, 0);
        }
        xv::routes::fs_destroy_process_files.send(resources->files);
        resources->~ProcessResources();
        xv::routes::memory_free_object.send(resources);
      }
      ThreadStateManager::of(*c.process).resources_ = nullptr;
    }
    ExecStateManager::of(*c.process).exec_snapshot_.reset();
  }
  static void
  reset_identity(Context &c) noexcept {
    c.process->pid = 0;
    c.process->replace_name(nullptr);
    WaitStateManager::of(*c.process).chan = nullptr;
    SignalStateManager::of(*c.process).killed = 0;
    SignalStateManager::of(*c.process).pending_signals_.reset();
    SignalStateManager::of(*c.process).signal_depth_ = 0;
    SignalStateManager::of(*c.process).suspended_mask_ = SignalStateManager::of(*c.process).suspend_restarted_ =
        SignalStateManager::of(*c.process).syscall_interrupted_ = false;
    WaitStateManager::of(*c.process).interruptible_ = false;
    ThreadStateManager::of(*c.process).xstate = 0;
    ThreadStateManager::of(*c.process).exit_signal_ = SignalStateManager::of(*c.process).stop_signal_ = 0;
    c.owner.families_.clear_wait_record(*c.process);
  }

  static void
  detach(Context &c) noexcept {
    c.owner.families_.detach(*c.process);
  }

  static void
  release(Context &c) noexcept {
    c.owner.store_.release(c.process);
  }
  struct Group;
  struct Trapframe;
  struct Image;
  struct Reset;
  struct Detach;
  struct Release;
  using Graph = flow::graph<
      Group,
      flow::types<flow::node<Group, flow::action<&group>,
                             flow::branch<flow::condition<&has_trapframe>,
                                          flow::go<Trapframe>, flow::go<Image>>>,
                  flow::node<Trapframe, flow::action<&free_trapframe>, flow::go<Image>>,
                  flow::node<Image, flow::action<&image>, flow::go<Reset>>,
                  flow::node<Reset, flow::action<&reset_identity>, flow::go<Detach>>,
                  flow::node<Detach, flow::action<&detach>, flow::go<Release>>,
                  flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct ProcessManager::InitialFlow
{
  struct Context
  {
    ProcessManager &owner;
    Process *process = nullptr;
    bool grouped = false;
  };

  static void
  allocate(Context &c) noexcept {
    c.process = c.owner.allocate();
  }

  static bool
  allocated(Context &c) noexcept {
    return c.process != nullptr;
  }

  static void
  no_slot(Context &) noexcept {
    xv::print::panic("process: no initial process slot");
  }

  static void
  group(Context &c) noexcept {
    c.owner.initial_ = c.process;
    c.grouped = c.owner.groups_.create_initial(MembershipManager::of(*c.process), c.process->pid);
  }

  static bool
  grouped(Context &c) noexcept {
    return c.grouped;
  }

  static void
  no_session(Context &) noexcept {
    xv::print::panic("process: no initial session memory");
  }

  static void
  publish(Context &c) noexcept {
    c.owner.scheduler_.make_runnable.send(*c.process);
    c.process->lock.release();
  }
  struct Allocate;
  struct NoSlot;
  struct Group;
  struct NoSession;
  struct Publish;
  using Graph = flow::graph<
      Allocate,
      flow::types<flow::node<Allocate, flow::action<&allocate>,
                             flow::branch<flow::condition<&allocated>, flow::go<Group>,
                                          flow::go<NoSlot>>>,
                  flow::node<NoSlot, flow::action<&no_slot>, flow::stop>,
                  flow::node<Group, flow::action<&group>,
                             flow::branch<flow::condition<&grouped>, flow::go<Publish>,
                                          flow::go<NoSession>>>,
                  flow::node<NoSession, flow::action<&no_session>, flow::stop>,
                  flow::node<Publish, flow::action<&publish>, flow::stop>>>;
};

struct ProcessManager::ForkFlow
{
  struct Context
  {
    ProcessManager &owner;
    Process &parent;
    Process *child = nullptr;
    bool copied = false;
    int result = -1;
  };

  static void
  allocate(Context &c) noexcept {
    // Fork installs the parent region metadata immediately; avoid building
    // and then discarding an empty image's bootstrap regions.
    c.child = c.owner.allocate(ImageKind::Fork, c.parent.id());
  }

  static bool
  allocated(Context &c) noexcept {
    return c.child != nullptr;
  }

  static void
  image(Context &c) noexcept {
    c.child->lock.release();
    c.copied = xv::routes::vm_copy_to.send(internal::address_space(c.parent), internal::address_space(*c.child));
    c.child->lock.acquire();
  }

  static bool
  copied(Context &c) noexcept {
    return c.copied;
  }

  static void
  rollback(Context &c) noexcept {
    c.owner.reap(c.child);
  }

  static void
  signal_state(Context &c) noexcept {
    SignalStateManager::of(*c.child).pending_signals_.inherit_dispositions(SignalStateManager::of(c.parent).pending_signals_);
    SignalStateManager::of(*c.child).signal_depth_ = SignalStateManager::of(c.parent).signal_depth_;
    for (unsigned i = 0; i < SignalStateManager::of(c.parent).signal_depth_; ++i)
    {
      SignalStateManager::of(*c.child).signal_frames_[i] = SignalStateManager::of(c.parent).signal_frames_[i];
    }
  }

  static void
  registers(Context &c) noexcept {
    *ExecutionStateManager::of(*c.child).trapframe = *ExecutionStateManager::of(c.parent).trapframe;
    ExecutionStateManager::of(*c.child).trapframe->a0 = 0;
  }

  static bool inherit_files(Context &c) noexcept
  {
    return xv::routes::fs_inherit_process_files.send(internal::file_context(*c.child), internal::file_context(c.parent));
  }

  static void
  resources(Context &c) noexcept {
    internal::inherit_credentials(*c.child, c.parent);
    ExecStateManager::of(*c.child).exec_snapshot_.inherit(ExecStateManager::of(c.parent).exec_snapshot_);
    TaskFilesManager::of(*c.child).filesystem_worker_ = TaskFilesManager::of(c.parent).filesystem_worker_;
    c.child->replace_name(xv::routes::characters_retain.send(c.parent.name_));
    c.result = c.child->pid;
    c.child->lock.release();
  }

  static void
  family(Context &c) noexcept {
    c.owner.wait_lock_.acquire();
    auto &leader = c.parent.group_leader();
    c.owner.groups_.inherit(MembershipManager::of(*c.child), c.child->pid, MembershipManager::of(leader));
    c.owner.families_.attach(leader, *c.child);
    c.owner.wait_lock_.release();
  }

  static void
  publish(Context &c) noexcept {
    c.child->lock.acquire();
    c.owner.scheduler_.make_runnable.send(*c.child);
    c.child->lock.release();
  }
  struct Allocate;
  struct Image;
  struct Rollback;
  struct Signals;
  struct Registers;
  struct Files;
  struct Resources;
  struct Family;
  struct Publish;
  using Graph = flow::graph<
      Allocate,
      flow::types<flow::node<Allocate, flow::action<&allocate>,
                             flow::branch<flow::condition<&allocated>, flow::go<Image>,
                                          flow::stop>>,
                  flow::node<Image, flow::action<&image>,
                             flow::branch<flow::condition<&copied>, flow::go<Signals>,
                                          flow::go<Rollback>>>,
                  flow::node<Rollback, flow::action<&rollback>, flow::stop>,
                  flow::node<Signals, flow::action<&signal_state>, flow::go<Registers>>,
                  flow::node<Registers, flow::action<&registers>, flow::go<Files>>,
                  flow::node<Files, flow::noop,
                             flow::branch<flow::condition<&inherit_files>, flow::go<Resources>,
                                          flow::go<Rollback>>>,
                  flow::node<Resources, flow::action<&resources>, flow::go<Family>>,
                  flow::node<Family, flow::action<&family>, flow::go<Publish>>,
                  flow::node<Publish, flow::action<&publish>, flow::stop>>>;
};

struct ProcessManager::ReparentFlow
{
  struct Context
  {
    ProcessManager &owner;
    Process &parent;
    Process *child;
  };

  static void
  adopt(Context &c) noexcept {
    c.child->lock.acquire();
    c.owner.groups_.reparent(MembershipManager::of(*c.child), c.owner.initial_->pid);
    c.owner.families_.detach(*c.child);
    c.owner.families_.attach(*c.owner.initial_, *c.child);
    c.owner.refresh_child_events(*c.child);
  }

  static bool
  zombie(Context &c) noexcept {
    return c.child->state == ProcessState::Zombie;
  }

  static void
  notify(Context &c) noexcept {
    c.owner.post_child_signal(*c.child);
  }

  static void
  advance(Context &c) noexcept {
    c.child->lock.release();
    c.child = c.owner.families_.first_child(c.parent);
  }

  static bool
  more(Context &c) noexcept {
    return c.child != nullptr;
  }

  static void
  wake(Context &c) noexcept {
    c.owner.wakeup(c.owner.families_.wait_channel(*c.owner.initial_));
  }
  struct Adopt;
  struct Notify;
  struct Advance;
  struct Wake;
  using Graph = flow::graph<
      Adopt, flow::types<flow::node<Adopt, flow::action<&adopt>,
                                    flow::branch<flow::condition<&zombie>,
                                                 flow::go<Notify>, flow::go<Advance>>>,
                         flow::node<Notify, flow::action<&notify>, flow::go<Advance>>,
                         flow::node<Advance, flow::action<&advance>,
                                    flow::branch<flow::condition<&more>,
                                                 flow::go<Adopt>, flow::go<Wake>>>,
                         flow::node<Wake, flow::action<&wake>, flow::stop>>>;
};

struct ProcessManager::ExitFlow
{
  struct Context
  {
    ProcessManager &owner;
    Process &process;
    int status, signal;
  };

  static void
  terminal(Context &c) noexcept {
    c.owner.groups_.exit_terminal(MembershipManager::of(c.process));
  }

  static void
  cancel_wait(Context &c) noexcept {
    c.owner.waits_.cancel(c.process);
    internal::clear_file_pins(c.process);
  }

  static void
  close_files(Context &c) noexcept {
    xv::routes::vm_close_file_mappings.send(internal::address_space(c.process));
    xv::routes::fs_close_process_files.send(internal::file_context(c.process));
  }

  static void
  directory(Context &c) noexcept {
    xv::routes::ipc_collect_deferred_socket_cycles.send();
  }

  static void
  family(Context &c) noexcept {
    c.owner.wait_lock_.acquire();
    c.owner.reparent(&c.process);
    if (auto *parent = c.owner.families_.parent(c.process))
    {
      c.owner.wakeup(c.owner.families_.wait_channel(*parent));
    }
  }

  static void
  publish(Context &c) noexcept {
    c.process.lock.acquire();
    ThreadStateManager::of(c.process).xstate = c.status;
    ThreadStateManager::of(c.process).exit_signal_ = c.signal;
    c.process.state = ProcessState::Zombie;
    c.owner.post_child_signal(c.process);
    c.owner.wait_lock_.release();
  }

  static void
  suspend(Context &c) noexcept {
    c.owner.scheduler_.suspend.send();
    xv::print::panic("zombie exit");
  }
  struct Terminal;
  struct CancelWait;
  struct CloseFiles;
  struct Directory;
  struct Family;
  struct Publish;
  struct Suspend;
  using Graph = flow::graph<
      Terminal,
      flow::types<
          flow::node<Terminal, flow::action<&terminal>, flow::go<CancelWait>>,
          flow::node<CancelWait, flow::action<&cancel_wait>, flow::go<CloseFiles>>,
          flow::node<CloseFiles, flow::action<&close_files>, flow::go<Directory>>,
          flow::node<Directory, flow::action<&directory>, flow::go<Family>>,
          flow::node<Family, flow::action<&family>, flow::go<Publish>>,
          flow::node<Publish, flow::action<&publish>, flow::go<Suspend>>,
          flow::node<Suspend, flow::action<&suspend>, flow::stop>>>;
};

struct ProcessManager::KillFlow
{
  struct Context
  {
    ProcessManager &owner;
    int pid;
    Process *process = nullptr;
    int result = -1;
  };

  static void
  find(Context &c) noexcept {
    c.process = c.owner.store_.find_pid(c.pid);
  }

  static bool
  found(Context &c) noexcept {
    return c.process != nullptr;
  }

  static bool
  permitted(Context &c) noexcept {
    return !ThreadStateManager::of(*c.process).thread_slot_ &&
           c.process != c.owner.initial_ &&
           Credentials::may_signal(internal::credential_snapshot(*current()), internal::credential_snapshot(*c.process));
  }

  static void
  mark(Context &c) noexcept {
    SignalStateManager::of(*c.process).killed = 1;
    c.process->request_group_exit(SIGNAL_EXIT_STATUS(SIGKILL), SIGKILL);
    c.owner.wake_for_signal(*c.process);
  }

  static void
  unlock(Context &c) noexcept {
    c.process->lock.release();
  }

  static void
  notify(Context &c) noexcept {
    c.owner.wake_signal_waiters();
    c.result = 0;
  }
  struct Find;
  struct Permission;
  struct Mark;
  struct Unlock;
  struct Notify;
  struct Reject;
  using Graph = flow::graph<
      Find, flow::types<flow::node<Find, flow::action<&find>,
                                   flow::branch<flow::condition<&found>,
                                                flow::go<Permission>, flow::stop>>,
                        flow::node<Permission, flow::noop,
                                   flow::branch<flow::condition<&permitted>,
                                                flow::go<Mark>, flow::go<Reject>>>,
                        flow::node<Mark, flow::action<&mark>, flow::go<Unlock>>,
                        flow::node<Unlock, flow::action<&unlock>, flow::go<Notify>>,
                        flow::node<Notify, flow::action<&notify>, flow::stop>,
                        flow::node<Reject, flow::action<&unlock>, flow::stop>>>;
};

struct ProcessManager::InspectFlow
{
  struct Context
  {
    ProcessManager &owner;
    int pid;
    xv::fs::DescriptorVisitor visitor;
    void *output;
    Process *process = nullptr;
    bool permitted = false;
    int result = -1;
    xv::fs::PageBuffer *text = nullptr;
    ExecSnapshot::Field field = ExecSnapshot::Field::CommandLine;
    unsigned inspector = ~0U;
  };

  static void
  find(Context &c) noexcept {
    c.process = c.owner.store_.find_pid(c.pid);
  }

  static bool
  found(Context &c) noexcept {
    return c.process != nullptr;
  }

  static void
  credentials(Context &c) noexcept {
    auto caller = internal::credential_snapshot(*current()),
         target = internal::credential_snapshot(*c.process);
    unsigned inspector = c.inspector == ~0U ? caller.effective_uid : c.inspector;
    c.permitted = inspector == 0 ||
                  (inspector == target.uid && target.uid == target.effective_uid);
  }

  static bool
  permitted(Context &c) noexcept {
    return c.permitted;
  }

  static void
  inspect(Context &c) noexcept {
    if (c.text)
    {
      bool success =
          c.process->state == ProcessState::Zombie ||
          ExecStateManager::of(*c.process).exec_snapshot_.copy(
              c.field, c.text, +[](void *context, const void *bytes, unsigned count) {
                return xv::routes::fs_buffer_append.send(*static_cast<xv::fs::PageBuffer *>(context), bytes, count);
              });
      c.result = success ? 0 : -1;
    }
    else
    {
      c.result = xv::routes::fs_inspect_process_files.send(internal::file_context(*c.process), c.visitor, c.output);
    }
  }

  static void
  unlock(Context &c) noexcept {
    c.process->lock.release();
  }
  struct Find;
  struct Credentials;
  struct Inspect;
  struct Unlock;
  using Graph = flow::graph<
      Find, flow::types<flow::node<Find, flow::action<&find>,
                                   flow::branch<flow::condition<&found>,
                                                flow::go<Credentials>, flow::stop>>,
                        flow::node<Credentials, flow::action<&credentials>,
                                   flow::branch<flow::condition<&permitted>,
                                                flow::go<Inspect>, flow::go<Unlock>>>,
                        flow::node<Inspect, flow::action<&inspect>, flow::go<Unlock>>,
                        flow::node<Unlock, flow::action<&unlock>, flow::stop>>>;
};

void
ProcessManager::initialize() {
  pid_lock_.init("next pid");
  wait_lock_.init("process families");
  families_.initialize();
}

int
ProcessManager::allocate_pid() {
  int pid;

  pid_lock_.acquire();
  pid = next_pid_ <= 0x7fffffffU ? static_cast<int>(next_pid_++) : 0;
  pid_lock_.release();
  return pid;
}

// Allocation transfers a stable descriptor and its held process lock.
Process *
ProcessManager::allocate(ImageKind kind, int parent_pid) {
  AllocateFlow::Context context{*this, kind};
  (void)AllocateFlow::Graph::run<0>(context);
  if (context.result && kind != ImageKind::Thread &&
      !xv::routes::sandbox_attach.send(context.result->id(), parent_pid))
  {
    reap(context.result);
    return nullptr;
  }
  return context.result;
}

// Release process-owned resources and its descriptor,
// including user pages.
// p->lock must be held.
void
ProcessManager::reap(Process *p) {
  ReapFlow::Context context{*this, p};
  (void)ReapFlow::Graph::run<0>(context);
}

// Set up first user process.
void
ProcessManager::kernel_task_return() {
  auto *process = current();
  const auto work = ExecutionStateManager::of(*process).kernel_work_;
  process->lock.release();
  // A first kernel dispatch must enable interrupts just like first_return.
  // Entry is permanent; returning is a kernel programming error.
  xv::routes::run_kernel_work(work);
  xv::print::panic("kernel task returned");
}

void
ProcessManager::create_kernel_task(const char *name, xv::routes::KernelWork work) {
  pid_lock_.acquire();
  const int task_id = next_kernel_task_id_ <= 0x7fffffffU ?
      -static_cast<int>(next_kernel_task_id_++) : 0;
  pid_lock_.release();
  auto name_handle = Process::allocate_name(name);
  auto *process = store_.allocate_kernel_execution(task_id);
  if (!process)
  {
    xv::print::panic("kernel task allocation");
  }
  ExecutionStateManager::of(*process).kernel_work_ = work;
  process->replace_name(name_handle);
  ExecutionStateManager::of(*process).context.ra = reinterpret_cast<uint64>(kernel_task_return);
  ExecutionStateManager::of(*process).context.sp = ExecutionStateManager::of(*process).kstack + KSTACK_PAGES * PGSIZE;
  scheduler_.make_runnable.send(*process);
  process->lock.release();
}

void
ProcessManager::create_initial_process(void) {
  InitialFlow::Context context{*this};
  (void)InitialFlow::Graph::run<0>(context);
}

// Create a new process, copying the parent.
// Sets up child kernel stack to return as if from fork() system call.
int
ProcessManager::fork_process(void) {
  ForkFlow::Context context{*this, *current()};
  (void)ForkFlow::Graph::run<0>(context);
  return context.result;
}

// Pass p's abandoned children to init.
// Caller must hold wait_lock_.
void
ProcessManager::reparent(Process *p) {
  auto *child = families_.first_child(*p);
  if (!child)
  {
    return;
  }
  ReparentFlow::Context context{*this, *p, child};
  (void)ReparentFlow::Graph::run<0>(context);
}

// Exit the current process.  Does not return.
// An exited process remains in the zombie state
// until its parent calls wait().
void
ProcessManager::exit_process(int status, int signal) {
  Process *p = current();
  if (p == initial_)
  {
    xv::print::panic("init exiting");
  }
  if (__atomic_load_n(&ThreadStateManager::of(*p).resources_->threaded, __ATOMIC_ACQUIRE))
  {
    p->request_group_exit(status, signal);
    wake_signal_waiters();
    exit_thread(0);
  }
  ExitFlow::Context context{*this, *p, status, signal};
  (void)ExitFlow::Graph::run<0>(context);
  xv::print::panic("zombie exit");
}

// Wake up all processes sleeping on channel chan.
void
ProcessManager::wakeup(void *channel) {
  waits_.wake(channel);
}

// Kill the process with the given pid.
// The victim won't exit until it tries to return
// to user space (see usertrap() in trap.c).
int
ProcessManager::kill(int pid) {
  if (pid <= 0)
  {
    return -1;
  }

  KillFlow::Context context{*this, pid};
  (void)KillFlow::Graph::run<0>(context);
  return context.result;
}

void
ProcessManager::dump() {
  class Listing final : public ProcessVisitor
  {
  public:

    void
    visit(Process &process) override {
      static const char *states[] = {"unused", "used",    "sleep",  "runble",
                                     "run",    "stopped", "zombie", "thread-zombie"};
      if (process.state == ProcessState::Unused)
      {
        return;
      }
      auto index = static_cast<unsigned>(process.state);
      const char *state =
          index < xv::runtime::array_size(states) ? states[index] : "???";
      xv::print::printk("%d %s %s\n", process.pid, state, process.debug_name());
    }
  };

  xv::print::printk("\n");
  Listing listing;
  store_.visit(listing);
}

bool
ProcessManager::snapshot_after(int after, ProcessInfo &result) {
  class Snapshot final : public ProcessVisitor
  {
  public:

    Snapshot(int after, ProcessInfo &result, ProcessGroups &groups, ProcessFamiliesManager &families)
        : after_(after), result_(result), groups_(groups), families_(families) {
    }

    void
    visit(Process &process) override {
      if (process.state == ProcessState::Unused || ThreadStateManager::of(process).thread_slot_ ||
          process.pid <= after_ || (found && process.pid >= result_.pid))
      {
        return;
      }
      result_ = {};
      result_.pid = process.pid;
      auto *parent = families_.parent(process);
      result_.parent = parent ? parent->id() : 0;
      result_.group = groups_.get_group(MembershipManager::of(process));
      result_.session = groups_.get_session(MembershipManager::of(process), 0);
      auto credentials = internal::credential_snapshot(process);
      result_.uid = credentials.uid;
      result_.effective_uid = credentials.effective_uid;
      result_.gid = credentials.gid;
      result_.effective_gid = credentials.effective_gid;
      result_.bytes = xv::routes::vm_observed_size.send(internal::address_space(process));
      const char states[] = "?USRRTZX";
      result_.state =
          process.state == ProcessState::ThreadZombie
              ? (__atomic_load_n(&ThreadStateManager::of(process).resources_->stop_reported, __ATOMIC_ACQUIRE)
                     ? 'T'
                     : 'R')
              : states[static_cast<unsigned>(process.state)];
      process.copy_name(result_.name);
      found = true;
    }

    bool found = false;

  private:

    int after_;
    ProcessInfo &result_;
    ProcessGroups &groups_;
    ProcessFamiliesManager &families_;
  } snapshot(after, result, groups_, families_);

  xv::sync::ScopedLock family(wait_lock_);
  store_.visit(snapshot);
  return snapshot.found;
}

bool
ProcessManager::snapshot_thread_after(int after, int pid, ThreadInfo &result) {
  class Snapshot final : public ProcessVisitor
  {
  public:

    Snapshot(int after, int pid, ThreadInfo &result, ProcessFamiliesManager &families)
        : after_(after), pid_(pid), result_(result), families_(families) {
    }

    void
    visit(Process &thread) override {
      if (thread.state == ProcessState::Unused || !ThreadStateManager::of(thread).resources_ ||
          thread.pid <= after_ || (pid_ && thread.id() != pid_) ||
          (found && thread.pid >= result_.tid))
      {
        return;
      }
      result_ = {};
      result_.tid = thread.pid;
      result_.pid = thread.id();
      auto &leader = thread.group_leader();
      auto *parent = families_.parent(leader);
      result_.parent = parent ? parent->id() : 0;
      result_.ticks = ExecutionStateManager::of(thread).cpu_ticks_;
      if (thread.state == ProcessState::Running && ExecutionStateManager::of(thread).cpu_started_)
      {
        result_.ticks += xv::routes::timer_clock_ticks.send() - ExecutionStateManager::of(thread).cpu_started_;
      }
      result_.bytes = xv::routes::vm_observed_size.send(internal::address_space(thread));
      const char states[] = "?USRRTZZ";
      result_.state = states[static_cast<unsigned>(thread.state)];
      thread.copy_name(result_.name);
      found = true;
    }

    bool found = false;

  private:

    int after_, pid_;
    ThreadInfo &result_;
    ProcessFamiliesManager &families_;
  } snapshot(after, pid, result, families_);

  xv::sync::ScopedLock family(wait_lock_);
  store_.visit(snapshot);
  return snapshot.found;
}

unsigned
ProcessManager::reclaim_inactive_mappings() {
  class Reclaim final : public ProcessVisitor
  {
  public:

    unsigned dropped = 0;

    void
    visit(Process &process) override {
      if (process.state == ProcessState::Sleeping ||
          process.state == ProcessState::Runnable ||
          process.state == ProcessState::Stopped)
      {
        dropped += xv::routes::vm_reclaim_inactive_mappings.send(internal::address_space(process));
      }
    }
  } visitor;

  store_.visit(visitor);
  return visitor.dropped;
}

int
ProcessManager::inspect_files(int pid, xv::fs::DescriptorVisitor visitor, void *output,
                              unsigned inspector) {
  if (pid < 1 ||
      (inspector != ~0U && internal::credential_snapshot(*current()).effective_uid != 0))
  {
    return -1;
  }

  InspectFlow::Context context{*this, pid, visitor, output};
  context.inspector = inspector;
  (void)InspectFlow::Graph::run<0>(context);
  return context.result;
}

bool
ProcessManager::inspect_exec(int pid, ExecSnapshot::Field field,
                             xv::fs::PageBuffer &result, unsigned inspector) {
  if (pid < 1 ||
      (inspector != ~0U && internal::credential_snapshot(*current()).effective_uid != 0))
  {
    return false;
  }
  InspectFlow::Context context{*this, pid, nullptr, nullptr};
  context.inspector = inspector;
  context.text = &result;
  context.field = field;
  (void)InspectFlow::Graph::run<0>(context);
  return context.result == 0;
}
} // namespace xv::process
