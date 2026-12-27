module;
#include "kernel/io/plugins.h"
#include "kernel/io/characters.h"
#include "kernel/core/support/placement_new.hpp"
module xv.plugins;

import xv.sync;
import xv.events;
import :assembly;
import xv.runtime;
import xv.routes;

namespace xv::plugins
{
namespace
{
struct Entry
{
  Handle handle = 0;
  unsigned version = 0;
  Phase phase{};
  State state{};
  xv::characters::Handle type = nullptr, name = nullptr;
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
        if (entry.handle == handle)
          return &entry;
  return nullptr;
}

Info snapshot(const Entry &entry)
{
  Info info{.handle = entry.handle, .version = entry.version, .phase = entry.phase, .state = entry.state};
  xv::runtime::copy_fixed(info.type, xv::routes::characters_view.send(entry.type, 0).data, sizeof(info.type));
  xv::runtime::copy_fixed(info.name, xv::routes::characters_view.send(entry.name, 0).data, sizeof(info.name));
  return info;
}

void
notify(EventType type, const Entry &entry)
{
  Event event{.type = type, .plugin = snapshot(entry)};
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
      if (!entry.handle)
        return &entry;
  return nullptr;
}
}

Handle
add(const char *type, const char *name, unsigned version, Phase phase)
{
  using xv::characters::Status;
  xv::characters::Handle entry_type{}, entry_name{};
  if (xv::routes::characters_copy_bytes.send(type, sizeof(Info::type), entry_type) != Status::Ok)
    return 0;
  if (xv::routes::characters_copy_bytes.send(name, sizeof(Info::name), entry_name) != Status::Ok)
  {
    xv::routes::characters_release.send(entry_type);
    return 0;
  }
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
    *entry = {.handle = ++next_handle, .version = version, .phase = phase,
              .type = entry_type, .name = entry_name};
    ++active_entries;
    notify(EventType::Registered, *entry);
    result = entry->handle;
  }
  lock.release();
  if (storage)
    release_registry_page(storage);
  if (!result)
  {
    xv::routes::characters_release.send(entry_type);
    xv::routes::characters_release.send(entry_name);
  }
  return result;
}

Operation
begin(Handle plugin, const Handle *requirements, unsigned count)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  if (!entry || (entry->state != State::Registered && entry->state != State::Failed))
    return {};
  for (unsigned i = 0; i < count; ++i)
  {
    auto *dependency = find(requirements[i]);
    if (!dependency || dependency->state != State::Active)
      return {};
  }
  entry->operation = ++next_operation;
  entry->state = State::Activating;
  notify(EventType::Changed, *entry);
  return {plugin, entry->operation};
}

bool
complete(Operation operation, bool success)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(operation.plugin);
  if (!entry || !operation.token || entry->operation != operation.token ||
      entry->state != State::Activating)
    return false;
  entry->operation = 0;
  entry->state = success ? State::Active : State::Failed;
  notify(EventType::Changed, *entry);
  return true;
}

bool
deactivate(Handle plugin)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  if (!entry || entry->state != State::Active)
    return false;
  entry->state = State::Registered;
  notify(EventType::Changed, *entry);
  return true;
}

bool
remove(Handle plugin)
{
  xv::characters::Handle type, name;
  {
    xv::sync::ScopedLock guard(lock);
    auto *entry = find(plugin);
    if (!entry || entry->state == State::Activating)
      return false;
    notify(EventType::Removed, *entry);
    type = entry->type;
    name = entry->name;
    *entry = {};
    --active_entries;
  }
  xv::routes::characters_release.send(type);
  xv::routes::characters_release.send(name);
  return true;
}

bool
ready(Handle plugin)
{
  xv::sync::ScopedLock guard(lock);
  auto *entry = find(plugin);
  return entry && entry->state == State::Active;
}

bool
info(unsigned ordinal, Info &out)
{
  xv::sync::ScopedLock guard(lock);
  for (auto *page = pages; page; page = page->next)
    for (const auto &entry : page->entries)
      if (entry.handle && !ordinal--)
      {
        out = snapshot(entry);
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
