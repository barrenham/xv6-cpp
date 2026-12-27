module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/stat.h"
#include "kernel/io/characters.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/route_status.h"

module xv.fs;

import :kpaths;
import :resident;
import xv.routes;

namespace xv::fs
{
namespace
{
class Output
{
public:
  Output(unsigned long offset, void *data, unsigned capacity)
      : offset_(offset), data_(static_cast<char *>(data)), capacity_(capacity) {}

  void append(const char *text)
  {
    while (*text)
    {
      if (size_++ >= offset_ && written_ < capacity_)
        data_[written_++] = *text;
      ++text;
    }
  }

  void number(unsigned value)
  {
    char digits[11]{};
    auto *next = digits + sizeof(digits) - 1;
    do
    {
      *--next = '0' + value % 10;
      value /= 10;
    } while (value);
    append(next);
  }

  unsigned size() const { return size_; }
  unsigned written() const { return written_; }

private:
  unsigned long offset_;
  char *data_;
  unsigned capacity_;
  unsigned size_ = 0;
  unsigned written_ = 0;
};
}

RouteFilesystem::~RouteFilesystem()
{
  while (last_ != &root_)
  {
    auto *node = last_;
    last_ = node->previous;
    xv::routes::characters_release.send(node->name);
    release_backend_memory(node);
  }
}

RouteFilesystem::Node *RouteFilesystem::child(Node &parent, const char *name, unsigned length)
{
  for (auto *node = parent.first_child; node; node = node->sibling)
  {
    auto current = xv::routes::characters_view.send(node->name, 0);
    if (current.size != length)
      continue;
    unsigned i = 0;
    while (i < length && current.data[i] == name[i])
      ++i;
    if (i == length)
      return node;
  }
  return nullptr;
}

RouteFilesystem::Node *RouteFilesystem::insert_path(const char *path)
{
  auto *parent = &root_;
  while (*path == '/')
  {
    const char *segment = ++path;
    while (*path && *path != '/')
      ++path;
    const auto length = unsigned(path - segment);
    if (!parent->directory() || !length)
      return nullptr;
    auto *node = child(*parent, segment, length);
    if (!node)
    {
      auto *memory = allocate_backend_memory(sizeof(Node));
      if (!memory)
        return nullptr;
      node = new (memory) Node;
      if (xv::routes::characters_create.send(xv::characters::Encoding::Bytes, {segment, length}, node->name)
          != xv::characters::Status::Ok)
      {
        release_backend_memory(node);
        return nullptr;
      }
      node->id = last_->id + 1;
      node->previous = last_;
      last_ = node;
      node->parent = parent;
      if (parent->last_child)
        parent->last_child->sibling = node;
      else
        parent->first_child = node;
      parent->last_child = node;
    }
    parent = node;
  }
  return parent;
}

bool RouteFilesystem::initialize()
{
  root_.parent = &root_;
  xv::route_status::PathInfo row{};
  for (unsigned index = 0; xv::routes::routing_read_path.send(index, row); ++index)
  {
    auto *node = insert_path(row.path);
    if (!node || node == &root_ || node->first_child || !node->directory())
      return false;
    node->route = index;
  }
  return true;
}

RouteFilesystem::Node *RouteFilesystem::find(unsigned id)
{
  for (auto *node = last_; node && node->id >= id; node = node->previous)
    if (node->id == id)
      return node;
  return nullptr;
}

unsigned RouteFilesystem::render(unsigned index, unsigned long offset, void *data, unsigned count)
{
  using namespace xv::route_status;
  PathInfo row{};
  if (!xv::routes::routing_read_path.send(index, row))
    return 0;
  const auto description = xv::routes::routing_read_description.send(index);
  Output output(offset, data, count);
  output.append("说明（中文）\n");
  output.append(description.chinese);
  output.append("\n\nDescription (English)\n");
  output.append(description.english);
  output.append("\n\npath ");
  output.append(row.path);
  output.append("\nreceiver ");
  output.append(row.route.receiver);
  output.append("\ntype ");
  output.append(row.route.kind == Kind::Notification ? "notification" : "request");
  output.append("\nhandlers ");
  output.number(row.route.handlers);
  output.append("\n");
  for (unsigned ordinal = 0; ; ++ordinal)
  {
    PathInfo dependency{};
    if (!xv::routes::routing_read_path.send(DependencyQuery | (ordinal << IndexBits) | index, dependency))
      break;
    output.append("requires ");
    output.append(dependency.path);
    output.append("\n");
  }
  return data ? output.written() : output.size();
}

void RouteFilesystem::describe(const Node &node, ::userfs::Attributes &out)
{
  if (node.directory())
    out = {node.id, 0, 0, 0, 0555, T_DIR, 1};
  else
    out = {node.id, render(node.route, 0, nullptr, 0), 0, 0, 0444, T_FILE, 1};
}

::userfs::Attributes RouteFilesystem::root()
{
  ::userfs::Attributes attrs{};
  describe(root_, attrs);
  return attrs;
}

int RouteFilesystem::lookup(unsigned id, const char *name, ::userfs::Attributes &out)
{
  auto *parent = find(id);
  if (!parent || !parent->directory())
    return -ENOTDIR;
  if (name[0] == '.' && !name[1])
    return getattr(id, out);
  if (name[0] == '.' && name[1] == '.' && !name[2])
    return getattr(parent->parent->id, out);
  unsigned length = 0;
  while (name[length])
    ++length;
  auto *node = child(*parent, name, length);
  if (!node)
    return -ENOENT;
  describe(*node, out);
  return 0;
}

int RouteFilesystem::getattr(unsigned id, ::userfs::Attributes &out)
{
  auto *node = find(id);
  if (!node)
    return -ENOENT;
  describe(*node, out);
  return 0;
}

int RouteFilesystem::readdir(unsigned id, unsigned long offset, ::userfs::Entry &out)
{
  auto *parent = find(id);
  if (!parent || !parent->directory())
    return -ENOTDIR;
  auto *entry = offset == 0 ? parent : offset == 1 ? parent->parent : parent->first_child;
  for (unsigned long i = 2; entry && i < offset; ++i)
    entry = entry->sibling;
  if (!entry)
    return 0;
  const char *name = offset == 0 ? "." : offset == 1 ? ".." : xv::routes::characters_view.send(entry->name, 0).data;
  unsigned i = 0;
  for (; name[i]; ++i)
    out.name[i] = name[i];
  out.name[i] = '\0';
  describe(*entry, out.attributes);
  out.next = offset + 1;
  return 1;
}

int RouteFilesystem::read(unsigned id, unsigned long offset, void *data, unsigned count)
{
  auto *node = find(id);
  if (!node)
    return -ENOENT;
  if (node->directory())
    return -EISDIR;
  return render(node->route, offset, data, count);
}
}
