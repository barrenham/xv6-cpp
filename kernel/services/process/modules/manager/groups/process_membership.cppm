module xv.process:manager.groups.membership;

import :manager.records.bindings;

namespace xv::process
{
struct ProcessGroup;
class Process;

class ProcessMembership final
{
public:

  constexpr explicit ProcessMembership(Process *owner = nullptr) : owner_(owner)
  {
  }

  // Borrowed only during a ProcessGroups callback; never retain after it returns.
  inline Process *owner() const
  {
    return owner_;
  }

  ProcessMembership(const ProcessMembership &) = delete;
  ProcessMembership &operator=(const ProcessMembership &) = delete;

  // Retirement check only: the owner must already have removed this member
  // from ProcessGroups, so no group operation can still mutate it.
  inline bool registered() const
  {
    return group_ != nullptr;
  }

private:

  friend class ProcessGroups;
  friend class MembershipManager;
  Process *owner_;
  int pid_ = 0;
  int parent_ = 0;
  bool execed_ = false;
  ProcessGroup *group_ = nullptr;
  ProcessMembership *next_ = nullptr;
};
class MembershipManager final
    : public TaskRecordManager<ProcessMembership, TaskRecordSlot::Membership>
{
public:
  static Token bind(TaskRecordBindings &bindings, ProcessMembership &membership, Process &process)
  {
    membership.owner_ = &process;
    return attach(bindings, membership);
  }
};
} // namespace xv::process
