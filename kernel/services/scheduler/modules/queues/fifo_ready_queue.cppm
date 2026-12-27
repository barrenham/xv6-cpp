module;
#include "kernel/services/scheduler/internal/task.h"
export module xv.scheduler:fifo_queue;

import :ready_queue;
import xv.sync;

export namespace xv::scheduler
{
class FifoReadyQueue : public ReadyQueue
{
public:

  constexpr FifoReadyQueue() = default;

  const char *name() const override
  {
    return "fifo";
  }

  const char *scheduler_name() const override { return "round-robin"; }

  void initialize() override;
  void enqueue(xv::scheduling::Task &task) override;
  xv::scheduling::Task *take(int hart) override;

private:

  xv::sync::SpinLock lock_;
  xv::scheduling::Task *head_ = nullptr;
  xv::scheduling::Task *tail_ = nullptr;
};
} // namespace xv::scheduler
