module xv.process:manager.families.process_families_manager;
import :manager.families.record;

import :manager.families;

namespace xv::process
{
void ProcessFamiliesManager::initialize()
{
  notification_lock_.init("child notifications");
}

void ProcessFamiliesManager::attach(Process &parent, Process &child)
{
  auto &family = record(parent);
  auto &member = record(child);
  member.parent_ = &parent;
  member.previous_ = family.last_child_;
  member.next_ = nullptr;
  if (member.previous_)
    record(*member.previous_).next_ = &child;
  else
    family.first_child_ = &child;
  family.last_child_ = &child;
}

void ProcessFamiliesManager::detach(Process &child)
{
  auto &member = record(child);
  if (!member.parent_)
    return;

  for (unsigned kind = 0; kind < 3; ++kind)
    set_event(child, kind, false);

  auto &family = record(*member.parent_);
  if (member.previous_)
    record(*member.previous_).next_ = member.next_;
  else
    family.first_child_ = member.next_;
  if (member.next_)
    record(*member.next_).previous_ = member.previous_;
  else
    family.last_child_ = member.previous_;
  member.parent_ = member.previous_ = member.next_ = nullptr;
}

void ProcessFamiliesManager::refresh_events(Process &child, bool exited, bool stop_pending)
{
  auto &state = record(child).wait_;
  if (!stop_pending)
    state.stopped = false;
  set_event(child, 0, exited);
  set_event(child, 1, !exited && state.stopped);
  set_event(child, 2, !exited && state.continued);
}

void ProcessFamiliesManager::report_stop(Process &child)
{
  auto &state = record(child).wait_;
  state.stopped = true;
  state.continued = false;
  state.notify = true;
}

void ProcessFamiliesManager::report_continue(Process &child)
{
  auto &state = record(child).wait_;
  state.stopped = false;
  state.continued = true;
  state.notify = true;
}

bool ProcessFamiliesManager::take_notification(Process &child)
{
  // SIGCHLD delivery is independent of waitpid consuming the event.
  auto &state = record(child).wait_;
  const bool pending = state.notify;
  state.notify = false;
  return pending;
}

void ProcessFamiliesManager::consume_wait_event(Process &child, bool stopped)
{
  auto &state = record(child).wait_;
  if (stopped)
    state.stopped = false;
  else
    state.continued = false;
}

void ProcessFamiliesManager::clear_wait_record(Process &child)
{
  cancel_notification(child);
  record(child).wait_ = {};
}

void ProcessFamiliesManager::set_event(Process &child, unsigned kind, bool pending)
{
  auto &member = record(child);
  const auto bit = 1U << kind;
  if (!member.parent_ || bool(member.pending_ & bit) == pending)
    return;

  auto &family = record(*member.parent_);
  auto &links = member.events_[kind];
  if (pending)
  {
    links.previous = family.event_tails_[kind];
    if (links.previous)
      record(*links.previous).events_[kind].next = &child;
    else
      family.event_heads_[kind] = &child;
    family.event_tails_[kind] = &child;
    member.pending_ |= bit;
  }
  else
  {
    if (links.previous)
      record(*links.previous).events_[kind].next = links.next;
    else
      family.event_heads_[kind] = links.next;
    if (links.next)
      record(*links.next).events_[kind].previous = links.previous;
    else
      family.event_tails_[kind] = links.previous;
    links = {};
    member.pending_ &= ~bit;
  }
}

void ProcessFamiliesManager::queue_notification(Process &child)
{
  xv::sync::ScopedLock guard(notification_lock_);
  auto &member = record(child);
  if (member.notify_queued_)
    return;

  member.notify_queued_ = true;
  member.notification_.next = notification_head_;
  if (notification_head_)
    record(*notification_head_).notification_.previous = &child;
  notification_head_ = &child;
}

void ProcessFamiliesManager::unlink_notification(FamilyRecord &member)
{
  auto &links = member.notification_;
  if (links.previous)
    record(*links.previous).notification_.next = links.next;
  else
    notification_head_ = links.next;
  if (links.next)
    record(*links.next).notification_.previous = links.previous;
  links = {};
  member.notify_queued_ = false;
}

void ProcessFamiliesManager::cancel_notification(Process &child)
{
  xv::sync::ScopedLock guard(notification_lock_);
  auto &member = record(child);
  if (member.notify_queued_)
    unlink_notification(member);
}

Process *ProcessFamiliesManager::pop_notification()
{
  xv::sync::ScopedLock guard(notification_lock_);
  auto *child = notification_head_;
  if (child)
    unlink_notification(record(*child));
  return child;
}
}
