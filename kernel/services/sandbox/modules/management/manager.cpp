module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/posix_errno.h"
#include "kernel/io/sandbox.h"
#include "kernel/services/sandbox/boundary/operation.h"

module xv.sandbox;
import :manager;
import xv.memory_routes;

namespace xv::sandbox
{
void Manager::initialize()
{
  lock_.init("sandbox");
}

Manager::Member *&Manager::bucket(int pid)
{
  return buckets_[static_cast<unsigned>(pid) % BucketCount];
}

Manager::Member *Manager::find(int pid)
{
  for (auto *member = bucket(pid); member; member = member->next)
    if (member->pid == pid)
      return member;
  return nullptr;
}

Manager::Profile *Manager::drop(Profile &profile)
{
  return --profile.members == 0 && &profile != &base_ ? &profile : nullptr;
}

bool Manager::attach(int pid, int parent)
{
  auto *storage = xv::routes::memory_allocate_object.send(sizeof(Member), alignof(Member));
  if (!storage)
    return false;

  lock_.acquire();
  auto *source = parent ? find(parent) : nullptr;
  const bool attached = (!parent || source) && !find(pid);
  if (attached)
  {
    auto *profile = source ? source->profile : &base_;
    ++profile->members;
    auto &head = bucket(pid);
    head = new (storage) Member{pid, profile, head};
  }
  lock_.release();

  if (!attached)
    xv::routes::memory_free_object.send(storage);
  return attached;
}

void Manager::detach(int pid)
{
  lock_.acquire();
  auto **link = &bucket(pid);
  while (*link && (*link)->pid != pid)
    link = &(*link)->next;
  auto *member = *link;
  Profile *unused = nullptr;
  if (member)
  {
    *link = member->next;
    unused = drop(*member->profile);
  }
  lock_.release();

  if (unused)
    xv::routes::memory_free_object.send(unused);
  if (member)
    xv::routes::memory_free_object.send(member);
}

bool Manager::authorize(int pid, sandbox_abi::Operation operation, unsigned long number)
{
  lock_.acquire();
  const auto *member = find(pid);
  const bool allowed = member &&
      (operation == sandbox_abi::Operation::UserPageFault ||
       (operation == sandbox_abi::Operation::SystemCall && !member->profile->info.denied.contains(number)));
  lock_.release();
  return allowed;
}

int Manager::inspect(int pid, sandbox_abi::Info &result)
{
  lock_.acquire();
  const auto *member = find(pid);
  const bool found = member != nullptr;
  if (found)
    result = member->profile->info;
  lock_.release();
  return found ? 0 : -ESRCH;
}

int Manager::restrict(int pid, const sandbox_abi::Denials &rules)
{
  auto *storage = xv::routes::memory_allocate_object.send(sizeof(Profile), alignof(Profile));
  if (!storage)
    return -ENOMEM;
  auto *profile = new (storage) Profile{};

  lock_.acquire();
  auto *member = find(pid);
  Profile *unused = profile;
  int result = -ESRCH;
  if (member)
  {
    auto &current = *member->profile;
    auto &merged = profile->info.denied.words;
    bool changed = false;
    for (unsigned i = 0; i < sizeof(merged) / sizeof(merged[0]); ++i)
    {
      merged[i] = current.info.denied.words[i] | rules.words[i];
      changed |= merged[i] != current.info.denied.words[i];
    }

    result = 0;
    if (changed && next_id_)
    {
      profile->info.id = next_id_++;
      profile->members = 1;
      member->profile = profile;
      unused = drop(current);
    }
    else if (changed)
      result = -EOVERFLOW;
  }
  lock_.release();

  if (unused)
    xv::routes::memory_free_object.send(unused);
  return result;
}
}
