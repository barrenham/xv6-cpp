module xv.process:manager.families;

import :manager.storage;
import :manager.families.record;
import xv.sync;

namespace xv::process
{
// Topology and wait queues use ProcessManager's family lock. Producers also
// hold the child lock when changing its reported state. The notification list
// has a separate lock so a producer never has to acquire the family lock.
class ProcessFamiliesManager final
{
public:
  constexpr explicit ProcessFamiliesManager(ProcessStore &store) : store_(store) {}

  void initialize();
  void attach(Process &parent, Process &child);
  void detach(Process &child);
  void queue_notification(Process &child);
  Process *pop_notification();

  Process *parent(Process &child) { return record(child).parent_; }
  Process *first_child(Process &parent) { return record(parent).first_child_; }
  Process *next_sibling(Process &child) { return record(child).next_; }
  Process *first_event(Process &parent, unsigned kind) { return record(parent).event_heads_[kind]; }
  Process *next_event(Process &child, unsigned kind) { return record(child).events_[kind].next; }
  bool has_event(Process &child, unsigned kind) { return record(child).pending_ & (1U << kind); }
  void *wait_channel(Process &parent) { return &record(parent).event_heads_; }
  void refresh_events(Process &child, bool exited, bool stop_pending);
  void report_stop(Process &child);
  void report_continue(Process &child);
  bool take_notification(Process &child);
  bool wait_claimed(Process &child) { return record(child).wait_.claimant != 0; }
  void claim_wait(Process &child, int tid) { record(child).wait_.claimant = tid; }
  void release_wait(Process &child) { record(child).wait_.claimant = 0; }
  void consume_wait_event(Process &child, bool stopped);
  void clear_wait_record(Process &child);

private:
  FamilyRecord &record(Process &process) { return store_.family_record(process); }
  void set_event(Process &child, unsigned kind, bool pending);
  void cancel_notification(Process &child);
  void unlink_notification(FamilyRecord &child);

  ProcessStore &store_;
  xv::sync::SpinLock notification_lock_;
  Process *notification_head_ = nullptr;
};
}
