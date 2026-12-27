module;
#include "kernel/services/process/boundary/wait_status.h"
#include "kernel/core/support/flow.h"

module xv.process:manager.families.wait_child;
import :manager.records;
import :signals;
import :manager.groups.membership;
import :arch;
import :lifecycle;
import :manager;
import xv.memory_routes;
import :manager.internal.coordinator;

namespace xv::process
{

namespace flow = xv::flow;

// Family lock protects queue membership, and the child lock protects the state
// that determines which wait events should be visible.
void ProcessManager::refresh_child_events(Process &child)
{
  families_.refresh_events(child, child.state == ProcessState::Zombie,
                           !ThreadStateManager::of(child).resources_ || SignalStateManager::of(child).pending_signals_.group_stop_signal());
}

void ProcessManager::queue_child_notification(Process &child)
{
  families_.queue_notification(child);
  __atomic_store_n(&child_notifications_, true, __ATOMIC_RELEASE);
}

void ProcessManager::collect_child_notifications()
{
  xv::sync::ScopedLock family(wait_lock_);

  class Groups final : public ProcessVisitor
  {
  public:

    explicit Groups(ProcessManager &manager) : manager_(manager) {
    }

    void
    visit(Process &process) override {
      auto *resources = ThreadStateManager::of(process).resources_;
      if (!resources || resources->leader != &process)
      {
        return;
      }
      bool continued =
          __atomic_exchange_n(&resources->continue_pending, false, __ATOMIC_ACQ_REL);
      if (process.state == ProcessState::Zombie)
      {
        return;
      }
      if (continued)
      {
        manager_.families_.report_continue(process);
        manager_.queue_child_notification(process);
      }
      manager_.report_group_stop(process);
    }

  private:

    ProcessManager &manager_;
  } groups(*this);

  store_.visit(groups);
  while (auto *child = families_.pop_notification())
  {
    child->lock.acquire();
    const bool notify = families_.take_notification(*child);
    if (notify) post_child_signal(*child);
    auto *parent = families_.parent(*child);
    child->lock.release();
    // Family lock pins the parent and excludes wait's check/register gap.
    if (notify && parent) wakeup(families_.wait_channel(*parent));
  }
}

struct ProcessManager::WaitFlow
{
  struct Context
  {
    ProcessManager &owner;
    Process &parent;
    int selector;
    unsigned long address;
    int options;
    bool encoded;
    int group;
    bool have_children = false, exited = false;
    Process *child = nullptr;
    unsigned event_kind = 0;
    int pid = -1, status = 0, result = -1;
  };

  static void select_event(Context &c) noexcept
  {
    auto &families = c.owner.families_;
    c.have_children = false;
    c.child = nullptr;
    if (c.selector > 0)
    {
      auto *candidate = c.owner.store_.find_pid(c.selector);
      if (candidate)
      {
        if (families.parent(*candidate) == &c.parent)
        {
          c.have_children = true;
          c.owner.refresh_child_events(*candidate);
          for (unsigned kind = 0; kind < 3; ++kind)
            if (!families.wait_claimed(*candidate) &&
                families.has_event(*candidate, kind) &&
                (!kind || (c.options & (kind == 1 ? WUNTRACED : WCONTINUED))))
            { c.child = candidate; c.event_kind = kind; break; }
        }
        if (!c.child) candidate->lock.release();
      }
    }
    else
    {
      // Examine pending events only. Exit-only wait never walks live children.
      for (unsigned kind = 0; kind < 3 && !c.child; ++kind)
      {
        if (kind && !(c.options & (kind == 1 ? WUNTRACED : WCONTINUED))) continue;
        for (auto *candidate = families.first_event(c.parent, kind); candidate;)
        {
          auto *next = families.next_event(*candidate, kind);
          candidate->lock.acquire();
          // SIGCONT publishes state before its deferred family notification.
          // Reconcile an old stop entry before exposing it to the caller.
          c.owner.refresh_child_events(*candidate);
          if (!families.wait_claimed(*candidate) &&
              families.has_event(*candidate, kind) &&
              (!c.group ||
               c.owner.groups_.get_group(MembershipManager::of(*candidate)) == c.group))
          { c.child = candidate; c.event_kind = kind; break; }
          candidate->lock.release();
          candidate = next;
        }
      }
      c.have_children = c.child || (!c.group && families.first_child(c.parent));
      // Group-filtered ECHILD still needs to distinguish live group members
      // from an empty group; group membership changes independently of events.
      if (!c.have_children && c.group)
        for (auto *candidate = families.first_child(c.parent); candidate; candidate = families.next_sibling(*candidate))
        {
          candidate->lock.acquire();
          c.have_children = c.owner.groups_.get_group(MembershipManager::of(*candidate)) == c.group;
          candidate->lock.release();
          if (c.have_children) break;
        }
    }
    if (c.child)
    {
      c.pid = c.child->pid;
      c.exited = c.child->state == ProcessState::Zombie;
      c.status =
          c.exited
              ? (c.encoded ? (ThreadStateManager::of(*c.child).exit_signal_ ? ThreadStateManager::of(*c.child).exit_signal_
                                                    : (ThreadStateManager::of(*c.child).xstate & 0xff) << 8)
                           : ThreadStateManager::of(*c.child).xstate)
          : c.event_kind == 1 ? (SignalStateManager::of(*c.child).stop_signal_ << 8) | 0x7f
                                 : 0xffff;
    }
  }

  static bool found(Context &c) noexcept
  {
    return c.child != nullptr;
  }

  static bool copy_status(Context &c) noexcept
  {
    c.owner.families_.claim_wait(*c.child, current()->thread_id());
    c.child->lock.release();
    c.owner.wait_lock_.release();
    bool copied = !c.address || xv::routes::vm_copy_out.send(internal::address_space(*current()), c.address, &c.status,
                                                             sizeof(c.status)) >= 0;
    c.owner.wait_lock_.acquire();
    c.child->lock.acquire();
    c.owner.families_.release_wait(*c.child);
    return copied;
  }

  static bool exited(Context &c) noexcept
  {
    return c.exited;
  }

  static void reap(Context &c) noexcept
  {
    c.owner.reap_group_workers(*c.child);
    c.owner.reap(c.child);
  }

  static void consume(Context &c) noexcept
  {
    c.owner.families_.consume_wait_event(*c.child, WIFSTOPPED(c.status));
    c.owner.refresh_child_events(*c.child);
    c.child->lock.release();
  }

  static void success(Context &c) noexcept
  {
    c.owner.wait_lock_.release();
    c.result = c.pid;
    c.owner.wakeup(c.owner.families_.wait_channel(c.parent));
  }

  static void unlock_child(Context &c) noexcept
  {
    c.child->lock.release();
  }

  static bool eligible(Context &c) noexcept
  {
    return c.have_children && !c.parent.is_killed();
  }

  static bool nonblocking(Context &c) noexcept
  {
    return c.options & WNOHANG;
  }

  static void nohang(Context &c) noexcept
  {
    c.owner.wait_lock_.release();
    c.result = 0;
  }

  static void wait(Context &c) noexcept
  {
    internal::prepare_wait(c.owner.families_.wait_channel(c.parent), true);
    c.owner.wait_lock_.release();
    internal::sleep_current();
    c.owner.wait_lock_.acquire();
  }

  static void failure(Context &c) noexcept
  {
    c.owner.wait_lock_.release();
    c.owner.wakeup(c.owner.families_.wait_channel(c.parent));
  }
  struct Scan;
  struct Copy;
  struct EventKind;
  struct Reap;
  struct Consume;
  struct Success;
  struct UnlockChild;
  struct Eligible;
  struct Nonblocking;
  struct NoHang;
  struct Wait;
  struct Failure;
  using Graph = flow::graph<
      Scan, flow::types<
                flow::node<Scan, flow::action<&select_event>,
                           flow::branch<flow::condition<&found>, flow::go<Copy>,
                                        flow::go<Eligible>>>,
                flow::node<Copy, flow::noop,
                           flow::branch<flow::condition<&copy_status>,
                                        flow::go<EventKind>, flow::go<UnlockChild>>>,
                flow::node<EventKind, flow::noop,
                           flow::branch<flow::condition<&exited>, flow::go<Reap>,
                                        flow::go<Consume>>>,
                flow::node<Reap, flow::action<&reap>, flow::go<Success>>,
                flow::node<Consume, flow::action<&consume>, flow::go<Success>>,
                flow::node<Success, flow::action<&success>, flow::stop>,
                flow::node<UnlockChild, flow::action<&unlock_child>, flow::go<Failure>>,
                flow::node<Eligible, flow::noop,
                           flow::branch<flow::condition<&eligible>,
                                        flow::go<Nonblocking>, flow::go<Failure>>>,
                flow::node<Nonblocking, flow::noop,
                           flow::branch<flow::condition<&nonblocking>, flow::go<NoHang>,
                                        flow::go<Wait>>>,
                flow::node<NoHang, flow::action<&nohang>, flow::stop>,
                flow::node<Wait, flow::action<&wait>, flow::go<Scan>>,
                flow::node<Failure, flow::action<&failure>, flow::stop>>>;
};

int ProcessManager::wait(unsigned long address)
{
  return wait_child(-1, address, 0, false);
}

int ProcessManager::waitpid(int pid, unsigned long address, int options)
{
  if ((options & ~(WNOHANG | WUNTRACED | WCONTINUED)) || pid < -0x7fffffff)
  {
    return -1;
  }
  return wait_child(pid, address, options, true);
}

int ProcessManager::wait_child(int selector, unsigned long address, int options,
                               bool encoded)
{
  Process *parent = &current()->group_leader();
  int group = selector == 0   ? groups_.get_group(MembershipManager::of(*parent))
              : selector < -1 ? -selector
                              : 0;
  wait_lock_.acquire();
  WaitFlow::Context context{*this, *parent, selector, address, options, encoded, group};
  (void)WaitFlow::Graph::run<0>(context);
  return context.result;
}
} // namespace xv::process
