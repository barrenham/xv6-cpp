module;
#include "kernel/routing/boundary/contracts/bound_request.h"
#include "kernel/core/support/placement_new.hpp"
#include "kernel/core/support/flow.h"

module xv.process:manager.wait.poll_wait;
import :manager.records;
import :manager;
import :signals;
import :manager.wait.records;
import :lifecycle;
import :poll_wait;
import :manager.wait;
import :poll_entry;
import :manager.storage.platform;

namespace xv::process
{
struct PollWait::Page
{
  Page *next = nullptr;
  unsigned used = 0;
  PollEntry entries[(4096 - 64) / sizeof(PollEntry)]{};
};

namespace flow = xv::flow;

struct PollWait::WatchFlow
{
  struct Context
  {
    PollWait &owner;
    void *channel;
  };

  static bool duplicate(Context &c) noexcept
  {
    for (unsigned i = 0; i < c.owner.inline_used_; ++i)
      if (c.owner.inline_entries_[i].channel == c.channel) return true;
    for (auto *page = c.owner.pages_; page; page = page->next)
    {
      for (unsigned i = 0; i < page->used; ++i)
      {
        if (page->entries[i].channel == c.channel)
        {
          return true;
        }
      }
    }
    return false;
  }

  static bool inline_space(Context &c) noexcept
  {
    return c.owner.inline_used_ < sizeof(c.owner.inline_entries_) / sizeof(PollEntry);
  }

  static void subscribe_inline(Context &c) noexcept
  {
    auto &entry = c.owner.inline_entries_[c.owner.inline_used_++];
    entry.owner = &c.owner;
    c.owner.channels_.subscribe(entry, c.channel);
  }

  static bool needs_page(Context &c) noexcept
  {
    return !c.owner.pages_ ||
           c.owner.pages_->used == sizeof(c.owner.pages_->entries) / sizeof(PollEntry);
  }

  static bool allocate(Context &c) noexcept
  {
    return c.owner.allocate_page() != nullptr;
  }

  static void subscribe(Context &c) noexcept
  {
    auto &entry = c.owner.pages_->entries[c.owner.pages_->used++];
    entry.owner = &c.owner;
    c.owner.channels_.subscribe(entry, c.channel);
  }
  struct Duplicate;
  struct Inline;
  struct InlineSubscribe;
  struct Capacity;
  struct Allocate;
  struct Subscribe;
  using Graph = flow::graph<
      Duplicate,
      flow::types<flow::node<Duplicate, flow::noop,
                             flow::branch<flow::condition<&duplicate>, flow::stop,
                                          flow::go<Inline>>>,
                  flow::node<Inline, flow::noop,
                             flow::branch<flow::condition<&inline_space>,
                                          flow::go<InlineSubscribe>, flow::go<Capacity>>>,
                  flow::node<InlineSubscribe, flow::action<&subscribe_inline>, flow::stop>,
                  flow::node<Capacity, flow::noop,
                             flow::branch<flow::condition<&needs_page>,
                                          flow::go<Allocate>, flow::go<Subscribe>>>,
                  flow::node<Allocate, flow::noop,
                             flow::branch<flow::condition<&allocate>,
                                          flow::go<Subscribe>, flow::stop>>,
                  flow::node<Subscribe, flow::action<&subscribe>, flow::stop>>>;
};

struct PollWait::ReleaseFlow
{
  struct Context
  {
    PollWait &owner;
    Page *page = nullptr;
  };

  static void timer(Context &c) noexcept
  {
    c.owner.channels_.remove_timer(c.owner);
  }

  static bool pages(Context &c) noexcept
  {
    return c.owner.pages_ != nullptr;
  }

  static void unsubscribe_inline(Context &c) noexcept
  {
    for (unsigned i = 0; i < c.owner.inline_used_; ++i)
      c.owner.channels_.unsubscribe(c.owner.inline_entries_[i]);
    c.owner.inline_used_ = 0;
  }

  static void unsubscribe(Context &c) noexcept
  {
    c.page = c.owner.pages_;
    for (unsigned i = 0; i < c.page->used; ++i)
    {
      c.owner.channels_.unsubscribe(c.page->entries[i]);
    }
    c.owner.pages_ = c.page->next;
  }

  static void free_page(Context &c) noexcept
  {
    c.page->~Page();
    detail::free_process_page(c.page);
  }
  struct Timer;
  struct Inline;
  struct Unsubscribe;
  struct Free;
  using Graph = flow::graph<
      Timer,
      flow::types<flow::node<Timer, flow::action<&timer>, flow::go<Inline>>,
                  flow::node<Inline, flow::action<&unsubscribe_inline>,
                             flow::branch<flow::condition<&pages>,
                                          flow::go<Unsubscribe>, flow::stop>>,
                  flow::node<Unsubscribe, flow::action<&unsubscribe>, flow::go<Free>>,
                  flow::node<Free, flow::action<&free_page>,
                             flow::branch<flow::condition<&pages>,
                                          flow::go<Unsubscribe>, flow::stop>>>>;
};

struct PollWait::SleepFlow
{
  struct Context
  {
    PollWait &owner;
    bool interruptible = true;
    bool interrupted = false;
  };

  static void prepare(Context &c) noexcept
  {
    c.owner.channels_.cancel(c.owner.process_);
    c.owner.process_.lock.acquire();
    c.interrupted =
        c.interruptible &&
        (SignalStateManager::of(c.owner.process_).killed || SignalStateManager::of(c.owner.process_).pending_signals_.interrupting());
    if (c.interruptible && SignalStateManager::of(c.owner.process_).pending_signals_.caught_signal())
    {
      SignalStateManager::of(c.owner.process_).syscall_interrupted_ = true;
    }
  }

  static bool
  ready(Context &c) noexcept {
    return !c.owner.triggered_ && !c.interrupted;
  }

  static void
  suspend(Context &c) noexcept {
    WaitStateManager::of(c.owner.process_).chan = &c.owner;
    WaitStateManager::of(c.owner.process_).interruptible_ = c.interruptible;
    c.owner.process_.state = ProcessState::Sleeping;
    c.owner.channels_.scheduler_.suspend.send();
    WaitStateManager::of(c.owner.process_).chan = nullptr;
    WaitStateManager::of(c.owner.process_).interruptible_ = false;
  }

  static void
  finish(Context &c) noexcept {
    c.owner.triggered_ = false;
    c.owner.process_.lock.release();
  }
  struct Prepare;
  struct Suspend;
  struct Finish;
  using Graph = flow::graph<
      Prepare,
      flow::types<flow::node<Prepare, flow::action<&prepare>,
                             flow::branch<flow::condition<&ready>, flow::go<Suspend>,
                                          flow::go<Finish>>>,
                  flow::node<Suspend, flow::action<&suspend>, flow::go<Finish>>,
                  flow::node<Finish, flow::action<&finish>, flow::stop>>>;
};

PollWait::Page *
PollWait::allocate_page() {
  static_assert(sizeof(Page) <= 4096);
  auto *storage = detail::allocate_process_page();
  if (!storage)
  {
    failed_ = true;
    return nullptr;
  }
  auto *page = new (storage) Page{};
  page->next = pages_;
  pages_ = page;
  return page;
}

PollWait *PollWait::open(Process &process, WaitChannels &channels)
{
  static_assert(sizeof(PollWait) <= 4096);
  auto *slots = static_cast<unsigned char *>(WaitStateManager::of(process).poll_storage_);
  for (unsigned slot = 0; slot < ReservedWaits; ++slot)
  {
    const unsigned bit = 1U << slot;
    if (WaitStateManager::of(process).poll_slots_ & bit)
      continue;
    WaitStateManager::of(process).poll_slots_ |= bit;
    return new (slots + slot * sizeof(PollWait)) PollWait(process, channels);
  }
  auto *page = detail::allocate_process_page();
  return page ? new (page) PollWait(process, channels) : nullptr;
}

void PollWait::close(PollWait &wait)
{
  auto &process = wait.process_;
  auto *slots = static_cast<unsigned char *>(WaitStateManager::of(process).poll_storage_);
  auto *storage = static_cast<void *>(&wait);
  wait.~PollWait();
  for (unsigned slot = 0; slot < ReservedWaits; ++slot)
  {
    if (storage == slots + slot * sizeof(PollWait))
    {
      WaitStateManager::of(process).poll_slots_ &= ~(1U << slot);
      return;
    }
  }
  detail::free_process_page(storage);
}

void PollWait::watch(void *channel)
{
  if (!channel || failed_)
  {
    return;
  }
  WatchFlow::Context context{*this, channel};
  (void)WatchFlow::Graph::run<0>(context);
}

PollWait::~PollWait()
{
  ReleaseFlow::Context context{*this};
  (void)ReleaseFlow::Graph::run<0>(context);
}

bool PollWait::triggered() const
{
  xv::sync::ScopedLock guard(process_.lock);
  return triggered_;
}

void PollWait::notify()
{
  // Caller holds the subscription bucket or timer lock, pinning this context.
  xv::sync::ScopedLock guard(process_.lock);
  triggered_ = true;
  if (WaitStateManager::of(process_).chan == this)
  {
    WaitStateManager::of(process_).chan = nullptr;
    WaitStateManager::of(process_).interruptible_ = false;
    if (process_.state == ProcessState::Sleeping)
    {
      channels_.scheduler_.make_runnable.send(process_);
    }
  }
}

void PollWait::set_deadline(unsigned long milliseconds)
{
  channels_.arm_timer(*this, milliseconds);
}

void PollWait::cancel_deadline()
{
  channels_.remove_timer(*this);
}

void
PollWait::sleep(bool interruptible) {
  SleepFlow::Context context{*this, interruptible};
  (void)SleepFlow::Graph::run<0>(context);
}

void
WaitChannels::subscribe(PollEntry &entry, void *channel) {
  auto &bucket = buckets_[index(channel)];
  xv::sync::ScopedLock guard(bucket.lock);
  entry.channel = channel;
  entry.next = bucket.pollers;
  bucket.pollers = &entry;
}

void WaitChannels::unsubscribe(PollEntry &entry)
{
  auto &bucket = buckets_[index(entry.channel)];
  xv::sync::ScopedLock guard(bucket.lock);
  auto **link = &bucket.pollers;
  while (*link && *link != &entry)
  {
    link = &(*link)->next;
  }
  if (!*link)
  {
    detail::storage_fail("poll: missing subscription");
  }
  *link = entry.next;
}

void WaitChannels::arm_timer(PollWait &wait, unsigned long deadline)
{
  xv::sync::ScopedLock guard(timer_lock_);
  if (!timers_.empty())
  {
    detail::synchronize_kernel_mappings();
  }
  timers_.reset(
      wait.timer_, deadline,
      [](void *owner) { static_cast<PollWait *>(owner)->notify(); }, &wait);
  next_deadline_ = timers_.next();
  detail::arm_deadline_timer(next_deadline_);
}

void WaitChannels::remove_timer(PollWait &wait)
{
  xv::sync::ScopedLock guard(timer_lock_);
  if (!timers_.empty())
  {
    detail::synchronize_kernel_mappings();
  }
  timers_.cancel(wait.timer_);
  next_deadline_ = timers_.next();
}

void WaitChannels::expire_timers(unsigned long milliseconds)
{
  xv::sync::ScopedLock guard(timer_lock_);
  if (next_deadline_ > milliseconds)
  {
    return;
  }
  if (!timers_.empty())
  {
    detail::synchronize_kernel_mappings();
  }
  timers_.expire(milliseconds);
  next_deadline_ = timers_.next();
}

unsigned long WaitChannels::next_timer()
{
  xv::sync::ScopedLock guard(timer_lock_);
  return next_deadline_;
}
} // namespace xv::process
