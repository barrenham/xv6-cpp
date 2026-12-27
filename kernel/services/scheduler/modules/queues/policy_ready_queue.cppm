module;
#include "kernel/services/scheduler/internal/task.h"
#include "kernel/services/scheduler/modules/policies/scheduling_policy.h"
export module xv.scheduler:policy_queue;
import :ready_queue;
import xv.sync;

export namespace xv::scheduler
{
class PolicyReadyQueue : public ReadyQueue
{
public:
  constexpr explicit PolicyReadyQueue(xv::scheduling::Kind kind) : policy_(kind) {}
  const char *name() const override
  {
    xv::sync::ScopedLock guard(lock_);
    switch (policy_.kind())
    {
    case xv::scheduling::Kind::Cfs: return "cfs";
    case xv::scheduling::Kind::RoundRobin: return "round-robin";
    case xv::scheduling::Kind::Feedback: return "mlfq";
    }
    return "unknown";
  }
  xv::scheduling::Kind policy_kind() const override
  {
    xv::sync::ScopedLock guard(lock_);
    return policy_.kind();
  }
  bool change_policy(xv::scheduling::Kind kind, xv::scheduling::Time quantum = xv::scheduling::DefaultQuantum) override;
  void policy_snapshot(unsigned &, unsigned long &, unsigned long &, unsigned long &) override;
  void initialize() override;
  void enqueue(xv::scheduling::Task &task) override;
  xv::scheduling::Task *take(int hart) override;
  void start(xv::scheduling::Task &task) override;
  void stop(xv::scheduling::Task &task) override;
  bool tick(xv::scheduling::Task &task, int hart) override;
private:
  mutable xv::sync::SpinLock lock_;
  xv::scheduling::RunQueue policy_;
};
} // namespace xv::scheduler
