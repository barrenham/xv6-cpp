module;
#include "kernel/io/plugins.h"
#include "kernel/core/support/placement_new.hpp"
module xv.plugins;

import xv.sync;
import xv.events;
import :assembly;
import xv.runtime;

namespace xv::plugins
{
namespace
{
struct Entry
{
  Info info{};
  unsigned long operation = 0;
};

// Account for boot syscall plugins as well as hardware and runtime providers.
constexpr unsigned Capacity = 512;
struct EntryPage
{
  EntryPage *next = nullptr;
  Entry entries[(4096 - sizeof(EntryPage *)) / sizeof(Entry)]{};
};
static_assert(sizeof(EntryPage) <= 4096);
EntryPage *pages = nullptr;
EntryPage **append_page = &pages;
unsigned active_entries = 0;
xv::events::Topic topic = 0;
constinit xv::sync::SpinLock lock;
Handle next_handle = 0;
unsigned long next_operation = 0;

Entry *
find(Handle handle)
{
  if (handle)
    for (auto *page = pages; page; page = page->next)
      for (auto &entry : page->entries)
        if (entry.info.handle == handle)
          return &entry;
  return nullptr;
}

void
notify(EventType type, const Entry &entry)
{
  Event event{.type = type, .plugin = entry.info};
  xv::events::publish(topic, &event, sizeof(event));
}
} // namespace

void initialize_registry()
{
  lock.init("plugins");
  topic = xv::events::declare("plugin-lifecycle", 1, sizeof(Event));
}

namespace
{
Entry *unused_entry()
{
  if (active_entries == Capacity)
    return nullptr;
  for (auto *page = pages; page; page = page->next)
    for (auto &entry : page->entries)
      if (!entry.info.handle)
        return &entry;
  return nullptr;
}
}

Handle
add(const char *type, const char *name, unsigned version, Phase phase)
{
  void *storage = nullptr;
  lock.acquire();
  auto *entry = unused_entry();
  if (!entry && active_entries < Capacity)
  {
    // Memory reclaim may use routes that reach the plugin registry.
    lock.release();
    storage = allocate_registry_page();
    lock.acquire();
    entry = unused_entry();
    if (!entry && storage && active_entries < Capacity)
    {
      auto *page = new (storage) EntryPage;
      *append_page = page;
      append_page = &page->next;
      entry = &page->entries[0];
      storage = nullptr;
    }
  }
  Handle result = 0;
  if (entry)
  {
    entry->info = {.handle = ++next_handle, .version = version, .phase = phase};
    xv::runtime::copy_fixed(entry->info.type, type, sizeof(entry->info.type));
    xv::runtime::copy_fixed(entry->info.name, name, sizeof(entry->info.name));
    ++active_entries;
    notify(EventType::Registered, *entry);
    result = entry->info.handle;
  }
  lock.release();
  if (storage)
    release_registry_page(storage);
  return result;
}

Operation
begin(Handle plugin, const Handle *requirements, unsigned count)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  if (!entry || (entry->info.state != State::Registered && entry->info.state != State::Failed))
    return {};
  for (unsigned i = 0; i < count; ++i)
  {
    auto *dependency = find(requirements[i]);
    if (!dependency || dependency->info.state != State::Active)
      return {};
  }
  entry->operation = ++next_operation;
  entry->info.state = State::Activating;
  notify(EventType::Changed, *entry);
  return {plugin, entry->operation};
}

bool
complete(Operation operation, bool success)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(operation.plugin);
  if (!entry || !operation.token || entry->operation != operation.token ||
      entry->info.state != State::Activating)
    return false;
  entry->operation = 0;
  entry->info.state = success ? State::Active : State::Failed;
  notify(EventType::Changed, *entry);
  return true;
}

bool
deactivate(Handle plugin)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  if (!entry || entry->info.state != State::Active)
    return false;
  entry->info.state = State::Registered;
  notify(EventType::Changed, *entry);
  return true;
}

bool
remove(Handle plugin)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  if (!entry || entry->info.state == State::Activating)
    return false;
  notify(EventType::Removed, *entry);
  *entry = {};
  --active_entries;
  return true;
}

bool
ready(Handle plugin)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  return entry && entry->info.state == State::Active;
}

bool
info(unsigned ordinal, Info &out)
{
  xv::sync::ScopedLock guard(lock);
  for (auto *page = pages; page; page = page->next)
    for (const auto &entry : page->entries)
      if (entry.info.handle && !ordinal--)
      {
        out = entry.info;
        return true;
      }
  return false;
}

bool
event_after(unsigned long after, Event &out)
{
  return xv::events::subscribe(topic, after, &out, sizeof(out), out.sequence, out.lost);
}
} // namespace xv::plugins
