module;
#include "kernel/core/support/rb_tree.h"
module xv.process:manager.storage.paged;

import :manager.storage;
import :manager.records.owner;
import :manager.records.execution;
import :manager.records.signals;
import :manager.records.exec;
import :manager.threads.records;
import :manager.families.record;
import :arch;
import :exec;
import :signals;
import :manager.files.records;
import :task_tokens;
import :lifecycle;
import :manager.groups.membership;
import :manager.wait.records;
import xv.sync;

namespace xv::process
{
// Stable descriptors share backing pages through an exact-size slab cache.
// Removal follows release of all execution/resource ownership.
class PagedProcessStore final : public ProcessStore
{
public:

  constexpr PagedProcessStore() = default;

  const char *name() const override
  {
    return "slab-registry";
  }

  void initialize() override;
  Process *allocate(int pid = 0) override;
  Process *allocate_kernel_execution(int task_id) override;
  void release(Process *process) override;
  Process *find(ProcessPredicate &predicate) override;
  Process *find_pid(int pid) override;
  Process *find_token(ProcessToken token) override;
  void visit(ProcessVisitor &visitor) override;
  FamilyRecord &family_record(Process &process) override;
  unsigned long count() const override;

private:

  struct AllocateFlow;
  struct ReleaseFlow;
  Process *allocate_execution(int task_id);
  static unsigned long next_serial();

  struct Node : xv::support::RbLinks<Node>, TaskRecordOwner
  {
    constexpr Node() = default;

    Node *next = nullptr, *previous = nullptr;
    int indexed_pid = 0;
    PagedProcessStore *owner = nullptr;
    ExecutionStateRecord execution;
    SignalStateRecord signals;
    ThreadStateRecord thread;
    TaskFilesRecord files;
    ExecStateRecord exec;
    WaitStateRecord wait;
    FamilyRecord family;
    ProcessMembership membership{nullptr};
  };

  static void bind_records(Node &node);

  struct Less
  {
    bool operator()(const Node &a, const Node &b) const { return a.indexed_pid < b.indexed_pid; }
  };
  xv::support::RbTree<Node, Less> pids_;

  mutable xv::sync::SpinLock lock_;
  Node *head_ = nullptr;
  Node *kernel_head_ = nullptr;
  unsigned long count_ = 0;
};
} // namespace xv::process
