module xv.process:manager.families.record;

import :manager.records.bindings;
import :lifecycle;

namespace xv::process
{
class FamilyRecord
{
public:
  bool detached() const
  {
    return !parent_ && !first_child_ && !last_child_ && !previous_ && !next_ &&
           !pending_ && !notify_queued_ && !wait_.claimant;
  }

private:
  friend class ProcessFamiliesManager;

  struct Links
  {
    Process *previous = nullptr;
    Process *next = nullptr;
  };

  Process *parent_ = nullptr;
  Process *first_child_ = nullptr;
  Process *last_child_ = nullptr;
  Process *previous_ = nullptr;
  Process *next_ = nullptr;
  Links events_[3]{};
  unsigned pending_ = 0;
  Process *event_heads_[3]{};
  Process *event_tails_[3]{};
  Links notification_{};
  bool notify_queued_ = false;
  struct WaitState
  {
    int claimant = 0;
    bool stopped = false;
    bool continued = false;
    bool notify = false;
  } wait_;
};
using FamilyStateManager = TaskRecordManager<FamilyRecord, TaskRecordSlot::Family>;
}
