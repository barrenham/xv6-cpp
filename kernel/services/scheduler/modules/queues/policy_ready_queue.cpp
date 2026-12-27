module;
#include "kernel/services/scheduler/internal/task.h"
#include "kernel/services/scheduler/modules/policies/scheduling_policy.h"
module xv.scheduler;
import :policy_queue;
import :platform;

namespace xv::scheduler
{
void PolicyReadyQueue::initialize() { lock_.init("policy ready queue"); }

void PolicyReadyQueue::enqueue(xv::scheduling::Task &task)
{
  xv::sync::ScopedLock guard(lock_);
  if (task.queued || !policy_.enqueue(task.entity, detail::scheduling_time()))
    detail::queue_fail("policy queue: invalid enqueue");
  __atomic_store_n(&task.queued, true, __ATOMIC_RELEASE);
}

xv::scheduling::Task *PolicyReadyQueue::take(int hart)
{
  xv::sync::ScopedLock guard(lock_);
  auto *entry = policy_.take(detail::scheduling_time(), [hart](const xv::scheduling::Entity &entry) {
    return eligible(*static_cast<xv::scheduling::Task *>(entry.owner), hart);
  });
  if (!entry) return nullptr;
  auto *task = static_cast<xv::scheduling::Task *>(entry->owner);
  __atomic_store_n(&task->queued, false, __ATOMIC_RELEASE);
  return task;
}

void PolicyReadyQueue::start(xv::scheduling::Task &task)
{
  xv::sync::ScopedLock guard(lock_);
  if (!policy_.start(task.entity, detail::scheduling_time()))
    detail::queue_fail("policy queue: duplicate dispatch");
}

void PolicyReadyQueue::stop(xv::scheduling::Task &task)
{
  xv::sync::ScopedLock guard(lock_);
  policy_.stop(task.entity, detail::scheduling_time());
}

bool PolicyReadyQueue::tick(xv::scheduling::Task &task, int hart)
{
  xv::sync::ScopedLock guard(lock_);
  if (policy_.kind() == xv::scheduling::Kind::RoundRobin &&
      policy_.base_quantum() == xv::scheduling::DefaultQuantum)
    return true;
  return policy_.tick(task.entity, detail::scheduling_time(), [hart](const xv::scheduling::Entity &entry) {
    return eligible(*static_cast<xv::scheduling::Task *>(entry.owner), hart);
  });
}
bool
PolicyReadyQueue::change_policy(xv::scheduling::Kind kind, xv::scheduling::Time quantum) {
  xv::sync::ScopedLock guard(lock_);
  return policy_.change_policy(kind, detail::scheduling_time(), quantum);
}

void
PolicyReadyQueue::policy_snapshot(unsigned &kind, unsigned long &changes,
                                 unsigned long &waiting, unsigned long &running) {
  xv::sync::ScopedLock guard(lock_);
  kind = static_cast<unsigned>(policy_.kind());
  changes = policy_.changes();
  waiting = policy_.size();
  running = policy_.running_count();
}
} // namespace xv::scheduler
