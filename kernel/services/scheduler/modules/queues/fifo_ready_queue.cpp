module;
#include "kernel/services/scheduler/internal/task.h"
module xv.scheduler;
import :fifo_queue;
import :platform;

namespace xv::scheduler
{
void FifoReadyQueue::initialize()
{
  lock_.init("ready queue");
}

void FifoReadyQueue::enqueue(xv::scheduling::Task &task)
{
  xv::sync::ScopedLock guard(lock_);
  if (task.queued)
  {
    detail::queue_fail("ready queue: duplicate enqueue");
  }
  __atomic_store_n(&task.queued, true, __ATOMIC_RELEASE);
  task.next = nullptr;
  if (tail_)
  {
    tail_->next = &task;
  }
  else
  {
    head_ = &task;
  }
  tail_ = &task;
}

xv::scheduling::Task *FifoReadyQueue::take(int hart)
{
  xv::sync::ScopedLock guard(lock_);
  xv::scheduling::Task *previous = nullptr;
  for (auto *task = head_; task; task = task->next)
  {
    if (!eligible(*task, hart))
    {
      previous = task;
      continue;
    }
    if (previous)
    {
      previous->next = task->next;
    }
    else
    {
      head_ = task->next;
    }
    if (tail_ == task)
    {
      tail_ = previous;
    }
    task->next = nullptr;
    __atomic_store_n(&task->queued, false, __ATOMIC_RELEASE);
    return task;
  }
  return nullptr;
}
} // namespace xv::scheduler
