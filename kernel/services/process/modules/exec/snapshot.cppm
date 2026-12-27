module;
#include "kernel/core/support/param.h"
#include "kernel/io/characters.h"
#include "kernel/services/process/boundary/status.h"

module xv.process:exec.internal.snapshot;

import xv.routes;

namespace xv::exec
{
class Snapshot final
{
public:
  using Field = xv::process_abi::ExecField;
  using Sink = bool (*)(void *, const void *, unsigned);

  constexpr Snapshot() = default;
  ~Snapshot() { reset(); }
  Snapshot(const Snapshot &) = delete;
  Snapshot &operator=(const Snapshot &) = delete;

  void swap(Snapshot &other)
  {
    const auto previous = record_;
    record_ = other.record_;
    other.record_ = previous;
  }

  void inherit(const Snapshot &source)
  {
    if (this != &source)
    {
      auto next = source.record_;
      if (next.text)
        next.text = xv::routes::characters_retain.send(next.text);
      reset();
      record_ = next;
    }
  }

  void reset()
  {
    if (record_.text)
      xv::routes::characters_release.send(record_.text);
    record_ = {};
  }

  bool prepare(const char *path, char *const *arguments, char *const *environment)
  {
    if (!path)
      return false;
    Record next;
    xv::characters::View pieces[1 + MAXARG + MAXENV]{};
    unsigned count = 0, total = 0;
    if (!collect(path, pieces[count++], total))
      return false;
    next.path = total;
    if (!collect_group(arguments, MAXARG, pieces, count, total))
      return false;
    next.arguments = total - next.path;
    if (!collect_group(environment, MAXENV, pieces, count, total))
      return false;
    next.environment = total - next.path - next.arguments;
    if (xv::routes::characters_join.send(pieces, count, next.text) != xv::characters::Status::Ok)
      return false;
    reset();
    record_ = next;
    return true;
  }

  bool copy(Field field, void *context, Sink sink) const
  {
    if (!record_.text)
      return true;
    unsigned offset = 0, count = 0;
    switch (field)
    {
      case Field::Executable: count = record_.path - 1; break;
      case Field::CommandLine: offset = record_.path; count = record_.arguments; break;
      case Field::Environment: offset = record_.path + record_.arguments; count = record_.environment; break;
    }
    while (count)
    {
      const auto bytes = xv::routes::characters_view.send(record_.text, offset);
      const unsigned take = bytes.size < count ? bytes.size : count;
      if (!take || !sink(context, bytes.data, take))
        return false;
      offset += take;
      count -= take;
    }
    return true;
  }

private:
  struct Record
  {
    xv::characters::Handle text = nullptr;
    unsigned path = 0, arguments = 0, environment = 0;
  };

  static bool collect(const char *text, xv::characters::View &piece, unsigned &total)
  {
    constexpr unsigned Limit = 262144;
    unsigned length = 0;
    do
    {
      if (length == Limit - total)
        return false;
      ++length;
    } while (text[length - 1]);
    piece = {text, length};
    total += length;
    return true;
  }

  static bool collect_group(char *const *items, unsigned limit, xv::characters::View *pieces,
                            unsigned &count, unsigned &total)
  {
    for (unsigned i = 0; items && items[i]; ++i)
      if (i >= limit || !collect(items[i], pieces[count++], total))
        return false;
    return true;
  }

  Record record_;
};
}

namespace xv::process
{
using ExecSnapshot = xv::exec::Snapshot;
}
