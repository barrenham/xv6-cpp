module;
#include "kernel/services/scheduler/internal/task.h"
#include "kernel/services/scheduler/modules/policies/scheduling_policy.h"
export module xv.scheduler:ready_queue;

export namespace xv::scheduler
{

class ReadyQueue
{
public:

  virtual const char *name() const = 0;
  virtual void initialize() = 0;
  virtual xv::scheduling::Kind policy_kind() const { return xv::scheduling::Kind::RoundRobin; }
  virtual bool change_policy(xv::scheduling::Kind, xv::scheduling::Time = xv::scheduling::DefaultQuantum) { return false; }
  virtual void policy_snapshot(unsigned &kind, unsigned long &changes,
                               unsigned long &waiting, unsigned long &running)
  {
    kind = static_cast<unsigned>(policy_kind());
    changes = waiting = running = 0;
  }
  // The caller owns the execution lifecycle; the queue owns its links.
  virtual void enqueue(xv::scheduling::Task &) = 0;
  virtual xv::scheduling::Task *take(int hart) = 0;
  virtual const char *scheduler_name() const { return name(); }
  virtual void start(xv::scheduling::Task &) {}
  virtual void stop(xv::scheduling::Task &) {}
  virtual bool tick(xv::scheduling::Task &, int) { return true; }

protected:

  constexpr ReadyQueue() = default;
  ~ReadyQueue() = default;

  static bool eligible(const xv::scheduling::Task &task, int hart)
  {
    const auto affinity = __atomic_load_n(&task.hart, __ATOMIC_ACQUIRE);
    return !__atomic_load_n(&task.dispatching, __ATOMIC_ACQUIRE) &&
           (affinity < 0 || affinity == hart);
  }
};
} // namespace xv::scheduler
