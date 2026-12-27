module;
#include "kernel/io/posix_errno.h"
module xv.process:manager.wait.word_wait;
import :manager.records;
import :manager.wait.records;
import :arch;
import :lifecycle;
import :manager;
import :poll_wait;
import xv.routes;
import xv.memory_routes;
import :manager.internal.coordinator;

namespace xv::process
{
namespace
{
struct Bucket
{
  xv::sync::SpinLock lock;
  Process *head = nullptr;
};

constinit Bucket buckets[64];

Bucket &
bucket(const void *group, unsigned long address) {
  auto identity = reinterpret_cast<unsigned long>(group);
  return buckets[((identity >> 12) ^ (address >> 2) ^ (address >> 12)) % 64];
}
} // namespace

int
ProcessManager::wait_word(unsigned long address, unsigned expected,
                          unsigned long deadline) {
  auto &thread = *current();
  unsigned value = 0;
  // Fault before taking the queue lock. Revalidate atomically under that lock
  // before publishing the wait, so a concurrent unlock cannot be lost.
  if (!xv::routes::vm_load_word.send(internal::address_space(thread), address, value))
  {
    return -EFAULT;
  }
  auto waiter = internal::create_poll_wait.send();
  auto &queue = bucket(ThreadStateManager::of(thread).resources_, address);
  queue.lock.acquire();
  if (!xv::routes::vm_load_word.send(internal::address_space(thread), address, value))
  {
    queue.lock.release();
    return -EFAULT;
  }
  if (value != expected)
  {
    queue.lock.release();
    return -EAGAIN;
  }
  if (thread.is_killed())
  {
    queue.lock.release();
    return -EINTR;
  }
  if (deadline && xv::routes::timer_clock_ticks.send() / 10000 >= deadline)
  {
    queue.lock.release();
    return -ETIMEDOUT;
  }
  waiter.watch(&WaitStateManager::of(thread).word_wait_address_);
  if (deadline)
  {
    waiter.set_deadline(deadline);
  }
  if (waiter.failed())
  {
    queue.lock.release();
    return -ENOMEM;
  }
  WaitStateManager::of(thread).word_waiting_ = true;
  WaitStateManager::of(thread).word_wait_address_ = address;
  WaitStateManager::of(thread).word_woken_ = false;
  WaitStateManager::of(thread).word_wait_next_ = queue.head;
  queue.head = &thread;
  queue.lock.release();
  waiter.sleep();
  queue.lock.acquire();
  auto **link = &queue.head;
  while (*link && *link != &thread)
  {
    link = &WaitStateManager::of(*(*link)).word_wait_next_;
  }
  if (*link)
  {
    *link = WaitStateManager::of(thread).word_wait_next_;
  }
  WaitStateManager::of(thread).word_wait_next_ = nullptr;
  WaitStateManager::of(thread).word_waiting_ = false;
  WaitStateManager::of(thread).word_wait_address_ = 0;
  bool woken = WaitStateManager::of(thread).word_woken_;
  WaitStateManager::of(thread).word_woken_ = false;
  queue.lock.release();
  if (thread.is_killed())
  {
    return -EINTR;
  }
  return !woken && deadline && xv::routes::timer_clock_ticks.send() / 10000 >= deadline ? -ETIMEDOUT : 0;
}

int
ProcessManager::wake_word(unsigned long address, unsigned count) {
  if (address % sizeof(unsigned))
  {
    return -EINVAL;
  }
  auto &caller = *current();
  auto &queue = bucket(ThreadStateManager::of(caller).resources_, address);
  xv::sync::ScopedLock guard(queue.lock);
  unsigned woken = 0;
  for (auto *thread = queue.head; thread && woken < count;
       thread = WaitStateManager::of(*thread).word_wait_next_)
  {
    if (ThreadStateManager::of(*thread).resources_ == ThreadStateManager::of(caller).resources_ &&
        WaitStateManager::of(*thread).word_wait_address_ == address && !WaitStateManager::of(*thread).word_woken_)
    {
      WaitStateManager::of(*thread).word_woken_ = true;
      wakeup(&WaitStateManager::of(*thread).word_wait_address_);
      ++woken;
    }
  }
  return woken;
}
} // namespace xv::process
