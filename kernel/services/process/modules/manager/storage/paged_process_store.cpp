module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/core/support/flow.h"
#include "kernel/core/support/rb_tree.h"

module xv.process:manager.storage.paged_process_store;
import :manager;
import :lifecycle;
import :manager.families.record;
import :manager.wait.records;
import :manager.groups.membership;
import :task_tokens;
import :signals;
import :exec;
import :arch;
import :manager.storage.paged;
import :manager.storage.platform;

namespace xv::process
{

namespace flow = xv::flow;

unsigned long PagedProcessStore::next_serial()
{
  static constinit unsigned long serial = 0;
  auto previous = __atomic_load_n(&serial, __ATOMIC_RELAXED);
  while (previous != ~0UL)
  {
    if (__atomic_compare_exchange_n(&serial, &previous, previous + 1, false,
                                    __ATOMIC_RELAXED, __ATOMIC_RELAXED))
      return previous + 1;
  }
  return 0;
}

void PagedProcessStore::bind_records(Node &node, ProcessToken token)
{
  node.records.owner_ = &node;
  node.records.identity_ = token;
  ExecutionStateManager::attach(node.records, node.execution);
  SignalStateManager::attach(node.records, node.signals);
  ThreadStateManager::attach(node.records, node.thread);
  TaskFilesManager::attach(node.records, node.files);
  ExecStateManager::attach(node.records, node.exec);
  WaitStateManager::attach(node.records, node.wait);
  FamilyStateManager::attach(node.records, node.family);
}


struct PagedProcessStore::AllocateFlow
{
  struct Context
  {
    PagedProcessStore &owner;
    int pid;
    bool published = false;
    void *page = nullptr;
    unsigned long stack = 0;
    Node *node = nullptr;
    Process *process = nullptr;
  };

  static void page(Context &c) noexcept
  {
    c.page = detail::allocate_process_object();
  }

  static bool has_page(Context &c) noexcept
  {
    return c.page != nullptr;
  }

  static void stack(Context &c) noexcept
  {
    c.stack = detail::allocate_kernel_stack();
  }

  static bool has_stack(Context &c) noexcept
  {
    return c.stack != 0;
  }

  static void rollback(Context &c) noexcept
  {
    if (c.node)
    {
      c.node->~Node();
      detail::free_kernel_stack(c.stack);
    }
    detail::free_process_object(c.page);
  }

  static void construct(Context &c) noexcept
  {
    c.node = new (c.page) Node{};
    c.node->owner = &c.owner;
    const auto serial = next_serial();
    if (!serial) return;
    bind_records(*c.node, {serial, c.pid});
    auto *task = detail::create_scheduling_task({c.node->storage});
    if (!task) return;
    c.node->execution.scheduling_task_ = task;
    c.process = ProcessStore::construct(c.node->storage, c.pid, c.node->records);
    MembershipManager::bind(c.node->records, c.node->membership, *c.process);
    set_stack(*c.process, c.stack);
  }

  static bool has_process(Context &c) noexcept { return c.process != nullptr; }

  static void publish(Context &c) noexcept
  {
    xv::sync::ScopedLock guard(c.owner.lock_);
    auto &head = c.pid < 0 ? c.owner.kernel_head_ : c.owner.head_;
    c.node->indexed_pid = c.pid > 0 ? c.pid : 0;
    if (c.node->indexed_pid && !c.owner.pids_.insert(*c.node)) return;
    c.node->next = head;
    if (head) head->previous = c.node;
    head = c.node;
    if (c.pid >= 0) ++c.owner.count_;
    c.published = true;
  }
  static bool published(Context &c) noexcept { return c.published; }

  static void discard(Context &c) noexcept
  {
    ProcessStore::retire(*c.process, c.node->family);
    ProcessStore::destroy(*c.process);
    c.node->~Node();
    detail::free_kernel_stack(c.stack);
    detail::free_process_object(c.node);
    c.process = nullptr;
  }
  struct Discard;
  struct Page;
  struct Stack;
  struct Rollback;
  struct Construct;
  struct Publish;
  using Graph = flow::graph<
      Page,
      flow::types<flow::node<Page, flow::action<&page>,
                             flow::branch<flow::condition<&has_page>, flow::go<Stack>,
                                          flow::stop>>,
                  flow::node<Stack, flow::action<&stack>,
                             flow::branch<flow::condition<&has_stack>,
                                          flow::go<Construct>, flow::go<Rollback>>>,
                  flow::node<Rollback, flow::action<&rollback>, flow::stop>,
                  flow::node<Construct, flow::action<&construct>,
                             flow::branch<flow::condition<&has_process>,
                                          flow::go<Publish>, flow::go<Rollback>>>,
                  flow::node<Publish, flow::action<&publish>,
                             flow::branch<flow::condition<&published>, flow::stop, flow::go<Discard>>>,
                  flow::node<Discard, flow::action<&discard>, flow::stop>>>;
};

struct PagedProcessStore::ReleaseFlow
{
  struct Context
  {
    PagedProcessStore &owner;
    Process &process;
    Node *node;
    unsigned long stack;
  };

  static void retire(Context &c) noexcept
  {
    ProcessStore::retire(c.process, c.node->family);
  }

  static void remove(Context &c) noexcept
  {
    xv::sync::ScopedLock guard(c.owner.lock_);
    const bool kernel = c.process.task_token().task_id < 0;
    auto &head = kernel ? c.owner.kernel_head_ : c.owner.head_;
    if (c.node->previous) c.node->previous->next = c.node->next;
    else if (head == c.node) head = c.node->next;
    else detail::storage_fail("process store: unknown descriptor");
    if (c.node->next) c.node->next->previous = c.node->previous;
    if (c.node->indexed_pid) c.owner.pids_.erase(*c.node);
    if (!kernel) --c.owner.count_;
    // A reader may own the process lock after dropping the registry lock.
    lock(c.process);
  }

  static void destroy(Context &c) noexcept
  {
    unlock(c.process);
    ProcessStore::destroy(c.process);
    c.node->~Node();
  }

  static void free_stack(Context &c) noexcept
  {
    detail::free_kernel_stack(c.stack);
  }

  static void free_page(Context &c) noexcept
  {
    detail::free_process_object(c.node);
  }
  struct Retire;
  struct Remove;
  struct Destroy;
  struct Stack;
  struct Page;
  using Graph = flow::graph<
      Retire, flow::types<flow::node<Retire, flow::action<&retire>, flow::go<Remove>>,
                          flow::node<Remove, flow::action<&remove>, flow::go<Destroy>>,
                          flow::node<Destroy, flow::action<&destroy>, flow::go<Stack>>,
                          flow::node<Stack, flow::action<&free_stack>, flow::go<Page>>,
                          flow::node<Page, flow::action<&free_page>, flow::stop>>>;
};

void PagedProcessStore::initialize()
{
  lock_.init("process registry");
  static_assert(sizeof(Node) <= 2048);
  detail::initialize_process_objects(sizeof(Node), alignof(Node));
}

Process *PagedProcessStore::process_at(Node &node)
{
  return __builtin_launder(reinterpret_cast<Process *>(node.storage));
}

PagedProcessStore::Node *PagedProcessStore::node_at(Process &process)
{
  return static_cast<Node *>(storage_node(process));
}

Process *PagedProcessStore::allocate(int pid)
{
  if (pid < 0) return nullptr;
  return allocate_execution(pid);
}

Process *PagedProcessStore::allocate_kernel_execution(int task_id)
{
  if (task_id >= 0) return nullptr;
  return allocate_execution(task_id);
}

Process *PagedProcessStore::allocate_execution(int task_id)
{
  AllocateFlow::Context context{*this, task_id};
  (void)AllocateFlow::Graph::run<0>(context);
  return context.process;
}

void PagedProcessStore::release(Process *process)
{
  auto *node = node_at(*process);
  if (!node || node->owner != this) detail::storage_fail("process store: foreign descriptor");
  auto stack = process->kernel_stack();
  ReleaseFlow::Context context{*this, *process, node, stack};
  (void)ReleaseFlow::Graph::run<0>(context);
}

Process *PagedProcessStore::find(ProcessPredicate &predicate)
{
  xv::sync::ScopedLock guard(lock_);
  for (auto *node = head_; node; node = node->next)
  {
    auto *process = process_at(*node);
    lock(*process);
    if (predicate.matches(*process))
    {
      return process;
    }
    unlock(*process);
  }
  return nullptr;
}

Process *PagedProcessStore::find_pid(int pid)
{
  if (pid <= 0) return nullptr;
  xv::sync::ScopedLock guard(lock_);
  auto *node = pids_.root();
  while (node && node->indexed_pid != pid)
    node = pid < node->indexed_pid ? node->left : node->right;
  if (!node) return nullptr;
  auto *process = process_at(*node);
  lock(*process);
  if (has_pid(*process, pid)) return process;
  unlock(*process);
  return nullptr;
}

Process *PagedProcessStore::find_token(ProcessToken token)
{
  if (!token) return nullptr;
  if (token.task_id > 0)
  {
    auto *process = find_pid(token.task_id);
    if (process && process->task_token() != token)
    {
      unlock(*process);
      return nullptr;
    }
    return process;
  }

  xv::sync::ScopedLock guard(lock_);
  for (auto *node = token.task_id < 0 ? kernel_head_ : head_; node; node = node->next)
  {
    if (node->records.identity() != token) continue;
    auto *process = process_at(*node);
    lock(*process);
    if (has_pid(*process, token.task_id)) return process;
    unlock(*process);
    break;
  }
  return nullptr;
}

void PagedProcessStore::visit(ProcessVisitor &visitor)
{
  xv::sync::ScopedLock guard(lock_);
  for (auto *node = head_; node; node = node->next)
  {
    auto *process = process_at(*node);
    lock(*process);
    visitor.visit(*process);
    unlock(*process);
  }
}

FamilyRecord &PagedProcessStore::family_record(Process &process)
{
  return FamilyStateManager::of(process);
}

unsigned long PagedProcessStore::count() const
{
  xv::sync::ScopedLock guard(lock_);
  return count_;
}
} // namespace xv::process
