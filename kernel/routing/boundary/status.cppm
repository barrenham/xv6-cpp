module;
#include "kernel/io/route_status.h"
#include "kernel/io/volume.h"

export module xv.route_status;

import xv.routes;
import xv.message_router;
import xv.device_routes;
import xv.socket_routes;
import xv.kernel_services;
import xv.plugin_routes;
import xv.memory_routes;
import xv.object_routes;

namespace xv::route_status
{
namespace
{
template <auto &Route>
void read_subscribers(Info &info)
{
  info.handlers = Route.subscribers();
}

struct Entry
{
  Info info;
  const char *path;
  void (*read)(Info &);
  bool optional = false;
};

template <auto &Route>
constexpr Entry describe(Info info, bool optional = false)
{
  return {info, Route.address.text, read_subscribers<Route>, optional};
}

constexpr Entry entries[] = {
#define XV_ROUTE(receiver, kind, name, ...) \
  describe<xv::routes::name>({#name, #receiver, Kind::kind, 0, 0}, Kind::kind == Kind::Notification),
#define XV_MOUNTED_ROUTE(mount, receiver, kind, name, ...) XV_ROUTE(receiver, kind, name, __VA_ARGS__)
#include "kernel/routing/boundary/routes.inc"
#include "kernel/routing/boundary/contracts/device_routes.inc"
#include "kernel/routing/boundary/contracts/socket_routes.inc"
#include "kernel/routing/boundary/contracts/plugin_routes.inc"
#undef XV_MOUNTED_ROUTE
#undef XV_ROUTE
#define XV_KERNEL_ROUTE(owner, kind, name, ...) \
  describe<xv::routes::name>({#name, #owner, Kind::kind, 0, 0}),
#include "kernel/routing/boundary/contracts/kernel_routes.inc"
#undef XV_KERNEL_ROUTE
#define XV_OBJECT_ROUTE(name, signature) \
  describe<xv::routes::io_object_##name>({"io_object_" #name, "io", Kind::Request, 0, 0}),
#define XV_OBJECT_CUSTOM_ROUTE XV_OBJECT_ROUTE
#include "kernel/io/boundary/object_routes.inc"
#undef XV_OBJECT_ROUTE
#undef XV_OBJECT_CUSTOM_ROUTE
#define XV_MAPPING_ROUTE(name, signature) \
  describe<xv::routes::mapping_##name>({"mapping_" #name, "memory", Kind::Request, 0, 0}),
#include "kernel/services/memory/boundary/mapping_routes.inc"
#undef XV_MAPPING_ROUTE
#define XV_MEMORY_SERVICE(name, ...) \
  describe<xv::routes::memory_##name>({"memory_" #name, "memory", Kind::Request, 0, 0}),
#include "kernel/services/memory/boundary/memory_services.inc"
#undef XV_MEMORY_SERVICE
#define XV_ADDRESS_ROUTE(name, ...) \
  describe<xv::routes::vm_##name>({"vm_" #name, "memory", Kind::Request, 0, 0}),
#include "kernel/services/memory/boundary/address_space_routes.inc"
#undef XV_ADDRESS_ROUTE
#define XV_VM_CLIENT_ROUTE(owner, name, signature, optional) \
  describe<xv::routes::name>({#name, #owner, Kind::Request, 0, 0}, optional),
#include "kernel/routing/boundary/contracts/vm_client_routes.inc"
#undef XV_VM_CLIENT_ROUTE
};

constexpr unsigned EntryCount = sizeof(entries) / sizeof(entries[0]);
static_assert(EntryCount <= IndexMask + 1);
static_assert(sizeof(PathInfo::path) == xv::routes::KernelRoutePath::Capacity);

constexpr bool equals(const char *first, const char *second)
{
  while (*first && *first == *second)
  {
    ++first;
    ++second;
  }
  return *first == *second;
}

constexpr unsigned long hash(const char *text)
{
  unsigned long value = 14695981039346656037UL;
  while (*text)
    value = (value ^ static_cast<unsigned char>(*text++)) * 1099511628211UL;
  return value;
}

struct PathIndex
{
  unsigned long hashes[EntryCount]{};

  consteval PathIndex()
  {
    for (unsigned i = 0; i < EntryCount; ++i)
      hashes[i] = hash(entries[i].path);
  }

  consteval bool unique() const
  {
    for (unsigned i = 0; i < EntryCount; ++i)
      for (unsigned j = 0; j < i; ++j)
        if (hashes[i] == hashes[j] && equals(entries[i].path, entries[j].path))
          return false;
    return true;
  }

  constexpr const Entry *find(const char *path) const
  {
    const auto key = hash(path);
    for (unsigned i = 0; i < EntryCount; ++i)
      if (hashes[i] == key && equals(path, entries[i].path))
        return &entries[i];
    return nullptr;
  }
};

constexpr PathIndex index_by_path;
static_assert(index_by_path.unique(), "duplicate function name under a KernelRoutePath mount");

struct DescriptionIndex
{
  Description rows[EntryCount]{};
  bool complete = true;

  consteval DescriptionIndex()
  {
    struct Record
    {
      const char *path;
      Description text;
    };
    constexpr Record records[] = {
#define XV_ROUTE_DESCRIPTION(path, chinese, english) {path, {chinese, english}},
#include "kernel/routing/boundary/contracts/route_descriptions.inc"
#undef XV_ROUTE_DESCRIPTION
    };
    for (const auto &record : records)
    {
      const auto *entry = index_by_path.find(record.path);
      if (!entry || !*record.text.chinese || !*record.text.english)
      {
        complete = false;
        continue;
      }
      auto &row = rows[entry - entries];
      if (row.chinese)
        complete = false;
      row = record.text;
    }
    for (const auto &row : rows)
      if (!row.chinese)
        complete = false;
  }
};

constexpr DescriptionIndex descriptions;
static_assert(descriptions.complete, "each kernel route must have one Chinese and English description");

Description read_description(unsigned index)
{
  return index < EntryCount ? descriptions.rows[index] : Description{};
}

struct Requirements
{
  const char *consumer;
  const char *const *paths;
  unsigned count;
};

template <unsigned Count>
constexpr Requirements requires_paths(const char *consumer, const char *const (&paths)[Count])
{
  return {consumer, paths, Count};
}

#define XV_SERVICE_REQUIRES(owner, ...) constexpr const char *service_##owner[] = {__VA_ARGS__};
#include "kernel/routing/boundary/contracts/requirements.inc"
#undef XV_SERVICE_REQUIRES

constexpr Requirements services[] = {
#define XV_SERVICE_REQUIRES(owner, ...) requires_paths(#owner, service_##owner),
#include "kernel/routing/boundary/contracts/requirements.inc"
#undef XV_SERVICE_REQUIRES
};

#define XV_FUNCTION_REQUIRES(id, path, ...) constexpr const char *function_##id[] = {__VA_ARGS__};
#include "kernel/routing/boundary/contracts/function_requirements.inc"
#undef XV_FUNCTION_REQUIRES

constexpr Requirements functions[] = {
#define XV_FUNCTION_REQUIRES(id, path, ...) requires_paths(path, function_##id),
#include "kernel/routing/boundary/contracts/function_requirements.inc"
#undef XV_FUNCTION_REQUIRES
};

const Requirements *requirements_for(const Requirements *groups, unsigned size, const char *key)
{
  for (unsigned i = 0; i < size; ++i)
    if (equals(groups[i].consumer, key))
      return &groups[i];
  return nullptr;
}

const Entry *dependency_at(const Entry &entry, unsigned position)
{
  const auto *own = requirements_for(functions, sizeof(functions) / sizeof(functions[0]), entry.path);
  if (own)
  {
    if (position < own->count)
      return index_by_path.find(own->paths[position]);
    position -= own->count;
  }
  const auto *service = requirements_for(services, sizeof(services) / sizeof(services[0]), entry.info.receiver);
  if (!service)
    return nullptr;
  for (unsigned i = 0; i < service->count; ++i)
  {
    bool listed = false;
    if (own)
      for (unsigned j = 0; j < own->count; ++j)
        listed |= equals(own->paths[j], service->paths[i]);
    if (!listed && position-- == 0)
      return index_by_path.find(service->paths[i]);
  }
  return nullptr;
}

bool registered(const Entry &entry)
{
  auto info = entry.info;
  entry.read(info);
  return info.kind == Kind::Notification || info.handlers;
}

Fault verify_requirements(const Requirements &group)
{
  for (unsigned i = 0; i < group.count; ++i)
  {
    const auto *entry = index_by_path.find(group.paths[i]);
    if (!entry)
      return {group.consumer, group.paths[i], "dependency path is absent"};
    if (!registered(*entry))
      return {group.consumer, group.paths[i], "dependency receiver is unregistered"};
  }
  return {};
}
}

export Fault verify()
{
  for (const auto &group : functions)
  {
    if (!index_by_path.find(group.consumer))
      return {group.consumer, group.consumer, "function declaration is absent"};
    if (auto fault = verify_requirements(group); fault.missing)
      return fault;
  }
  for (const auto &group : services)
    if (auto fault = verify_requirements(group); fault.missing)
      return fault;
  for (const auto &entry : entries)
    if (!entry.optional && !registered(entry))
      return {entry.info.receiver, entry.path, "required receiver is unregistered"};
  return {};
}

export bool read(unsigned index, Info &info)
{
  if (index >= EntryCount)
    return false;
  const auto &entry = entries[index];
  info = entry.info;
  entry.read(info);
  return true;
}

export bool read_path(unsigned query, PathInfo &info)
{
  const unsigned index = query & IndexMask;
  if (index >= EntryCount)
    return false;
  const auto *entry = &entries[index];
  if (query & DependencyQuery)
    entry = dependency_at(*entry, (query & ~QueryFlags) >> IndexBits);
  if (!entry)
    return false;
  info.route = entry->info;
  entry->read(info.route);
  unsigned i = 0;
  for (; entry->path[i]; ++i)
    info.path[i] = entry->path[i];
  info.path[i] = '\0';
  return true;
}
export void wire_routes()
{
  xv::routes::routing_read_path.bind(read_path);
  xv::routes::routing_read_info.bind(read);
  xv::routes::routing_read_description.bind(read_description);
}
}
