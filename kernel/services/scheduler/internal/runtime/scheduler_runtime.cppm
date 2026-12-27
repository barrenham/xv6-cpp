module;
#include "kernel/core/support/param.h"
#include "kernel/services/scheduler/internal/task.h"
module xv.scheduler:scheduler_runtime;

import :ready_queue;

namespace xv::scheduler
{
void release_task_reference(xv::scheduling::Task &task);

class SchedulerRuntime final
{
public:

  constexpr explicit SchedulerRuntime(ReadyQueue &ready) : ready_(&ready)
  {
  }

  const char *name() const
  {
    return ready_->scheduler_name();
  }

  bool change_policy(xv::scheduling::Kind kind, unsigned quantum_ticks)
  {
    return ready_->change_policy(kind, xv::scheduling::DefaultQuantum * quantum_ticks);
  }
  void snapshot(unsigned &kind, unsigned long &changes, unsigned long &waiting,
                unsigned long &running)
  {
    ready_->policy_snapshot(kind, changes, waiting, running);
  }

  // Boot-only binding; service initialize(kind) guards publication and reuse.
  void select(ReadyQueue &ready) { ready_ = &ready; }

  [[noreturn]] void run();
  void make_runnable(xv::scheduling::Task &task, bool waking);
  bool timer_tick();
  unsigned long wake_epoch() const;

private:

  unsigned long wake_epoch_[NCPU]{};

  ReadyQueue *ready_;
};
} // namespace xv::scheduler
