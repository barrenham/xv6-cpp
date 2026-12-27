module;
#if __STDC_HOSTED__
#include <cstdlib>
#endif
#include "kernel/routing/modules/events/journal.h"
#include "kernel/io/characters.h"
module xv.events;

import xv.sync;
import xv.routes;
import xv.runtime;
#if !__STDC_HOSTED__
import xv.memory_routes;
#endif

namespace xv::events
{
namespace
{
struct Message
{
  unsigned long sequence = 0, lost = 0;
  unsigned char data[112]{};
};

struct Stream
{
  xv::characters::Handle name = nullptr;
  unsigned version = 0, size = 0, retention = 0;
  Journal<Message, 128> messages;
};

constinit xv::sync::SpinLock lock;
constinit Stream streams[4]{};

void *allocate_storage()
{
#if __STDC_HOSTED__
  return std::aligned_alloc(4096, 4096);
#else
  return xv::routes::memory_allocate_page.send(0);
#endif
}

void release_storage(void *page)
{
#if __STDC_HOSTED__
  std::free(page);
#else
  xv::routes::memory_free_page.send(page, 0);
#endif
}

Stream *find_name(const char *name, Stream *&available)
{
  for (auto &stream : streams)
  {
    if (!stream.size)
    {
      if (!available)
        available = &stream;
    }
    else if (!xv::runtime::compare_text(xv::routes::characters_view.send(stream.name, 0).data, name, 32))
      return &stream;
  }
  return nullptr;
}

Topic match(const Stream &stream, unsigned version, unsigned size, unsigned retention)
{
  return stream.version == version && stream.size == size && stream.retention == retention
             ? &stream - streams + 1 : 0;
}

Stream *
find(Topic topic, unsigned size)
{
  if (!topic || topic > 4 || !size || streams[topic - 1].size != size)
    return nullptr;
  return &streams[topic - 1];
}
} // namespace

void
initialize()
{
  lock.init("kernel events");
}

Topic
declare(const char *name, unsigned version, unsigned record_size, unsigned retention)
{
  if (!name[0] || !version || !record_size || record_size > sizeof(Message::data) ||
      !retention || retention > 128)
    return 0;
  {
    xv::sync::ScopedLock guard(lock);
    Stream *available = nullptr;
    if (auto *existing = find_name(name, available))
      return match(*existing, version, record_size, retention);
    if (!available)
      return 0;
  }

  Journal<Message, 128> pending;
  if (!pending.initialize(retention, allocate_storage, release_storage))
    return 0;

  xv::characters::Handle label;
  if (xv::routes::characters_copy_bytes.send(name, 32, label) != xv::characters::Status::Ok)
  {
    pending.clear(release_storage);
    return 0;
  }

  Topic result = 0;
  {
    xv::sync::ScopedLock guard(lock);
    Stream *available = nullptr;
    if (auto *existing = find_name(name, available))
      result = match(*existing, version, record_size, retention);
    else if (available)
    {
      available->name = label;
      label = nullptr;
      available->version = version;
      available->size = record_size;
      available->retention = retention;
      available->messages.take(pending);
      result = available - streams + 1;
    }
  }
  pending.clear(release_storage);
  xv::routes::characters_release.send(label);
  return result;
}

bool
publish(Topic topic, const void *record, unsigned size)
{
  xv::sync::ScopedLock guard(lock);
  auto *stream = find(topic, size);
  if (!stream)
    return false;
  Message message{};
  xv::runtime::move(message.data, record, size);
  stream->messages.publish(message);
  return true;
}

bool
subscribe(Topic topic, unsigned long after, void *record, unsigned size,
          unsigned long &sequence, unsigned long &lost)
{
  xv::sync::ScopedLock guard(lock);
  auto *stream = find(topic, size);
  Message message;
  if (!stream || !stream->messages.read(after, message))
    return false;
  xv::runtime::move(record, message.data, size);
  sequence = message.sequence;
  lost = message.lost;
  return true;
}
} // namespace xv::events
