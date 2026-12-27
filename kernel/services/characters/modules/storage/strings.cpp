module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/characters.h"

module xv.characters;

import :storage;
import xv.memory_routes;
import xv.routes;

namespace xv::characters::storage
{
namespace
{
constexpr unsigned Page = 4096;
constexpr unsigned SlabLimit = 2048;

struct Chunk
{
  Chunk *next = nullptr;
};

struct Allocation
{
  unsigned long size;
  Chunk *continuation = nullptr;
  unsigned references = 1;
  bool paged;
};

constexpr unsigned First = Page - sizeof(Allocation);
constexpr unsigned Following = Page - sizeof(Chunk);

void destroy(Allocation *allocation)
{
  if (!allocation->paged)
  {
    xv::routes::memory_free_object.send(allocation);
    return;
  }
  auto *chunk = allocation->continuation;
  while (chunk)
  {
    auto *next = chunk->next;
    xv::routes::memory_free_page.send(chunk, 0);
    chunk = next;
  }
  xv::routes::memory_free_page.send(allocation, 0);
}

Allocation *allocate(unsigned long size)
{
  if (size == ~0UL)
    return nullptr;
  const unsigned long total = size + 1;
  const bool paged = total > SlabLimit - sizeof(Allocation);
  auto *memory = paged ? xv::routes::memory_allocate_page.send(0)
                       : xv::routes::memory_allocate_object.send(sizeof(Allocation) + total, alignof(Allocation));
  if (!memory)
    return nullptr;
  auto *allocation = new (memory) Allocation{.size = size, .paged = paged};
  auto **tail = &allocation->continuation;
  unsigned long remaining = total > First ? total - First : 0;
  while (remaining)
  {
    auto *page = xv::routes::memory_allocate_page.send(0);
    if (!page)
    {
      destroy(allocation);
      return nullptr;
    }
    auto *chunk = new (page) Chunk;
    *tail = chunk;
    tail = &chunk->next;
    remaining = remaining > Following ? remaining - Following : 0;
  }
  return allocation;
}

class Writer
{
public:
  Writer(char *buffer, unsigned long length) : cursor_(buffer), room_(length), remaining_(length) {}
  explicit Writer(Allocation &string)
      : Writer(reinterpret_cast<char *>(&string + 1), string.size + 1)
  {
    if (string.paged && room_ > First)
      room_ = First;
    next_ = string.continuation;
  }

  bool append(const char *data, unsigned long length)
  {
    if (length > remaining_)
      return false;
    remaining_ -= length;
    while (length)
    {
      if (!room_)
      {
        cursor_ = reinterpret_cast<char *>(next_ + 1);
        room_ = Following;
        next_ = next_->next;
      }
      const auto count = length < room_ ? length : room_;
      for (unsigned long i = 0; i < count; ++i)
        cursor_[i] = data[i];
      cursor_ += count;
      data += count;
      room_ -= count;
      length -= count;
    }
    return true;
  }

private:
  char *cursor_;
  unsigned long room_, remaining_;
  Chunk *next_ = nullptr;
};

Allocation *record(Handle handle)
{
  return reinterpret_cast<Allocation *>(const_cast<String *>(handle));
}

Result convert(Encoding from, View input, Encoding to, Writer *output)
{
  unsigned long length = 0;
  for (unsigned long offset = 0; offset < input.size;)
  {
    const auto scalar = xv::routes::drivers_charset_decode.send(from, {input.data + offset, input.size - offset});
    if (scalar.status != Status::Ok)
      return {scalar.status, 0};
    if (!scalar.size || scalar.size > input.size - offset)
      return {Status::InvalidSequence, 0};
    const auto code = xv::routes::drivers_charset_encode.send(to, scalar.value);
    if (code.status != Status::Ok)
      return {code.status, 0};
    if (!code.size || code.size > sizeof(code.bytes))
      return {Status::Unrepresentable, 0};
    if (length > ~0UL - code.size)
      return {Status::NoSpace, 0};
    if (output && !output->append(reinterpret_cast<const char *>(code.bytes), code.size))
      return {Status::NoSpace, 0};
    length += code.size;
    offset += scalar.size;
  }
  return {Status::Ok, length};
}
}

Status create(Encoding encoding, View input, Handle &out)
{
  out = nullptr;
  if (input.size && !input.data)
    return Status::InvalidSequence;
  Result size{Status::Ok, input.size};
  if (encoding != Encoding::Bytes)
  {
    if (!xv::routes::drivers_charset_available.send(encoding))
      return Status::InvalidEncoding;
    size = convert(encoding, input, Encoding::Utf8, nullptr);
    if (size.status != Status::Ok)
      return size.status;
  }
  auto *allocation = allocate(size.size);
  if (!allocation)
    return Status::NoMemory;
  Writer writer(*allocation);
  if (encoding == Encoding::Bytes)
    writer.append(input.data, input.size);
  else
  {
    auto copied = convert(encoding, input, Encoding::Utf8, &writer);
    if (copied.status != Status::Ok || copied.size != size.size)
    {
      destroy(allocation);
      return copied.status == Status::Ok ? Status::InvalidSequence : copied.status;
    }
  }
  writer.append("", 1);
  out = reinterpret_cast<Handle>(allocation);
  return Status::Ok;
}

Status join(const View *pieces, unsigned count, Handle &out)
{
  out = nullptr;
  if (count && !pieces)
    return Status::InvalidSequence;
  unsigned long length = 0;
  for (unsigned i = 0; i < count; ++i)
  {
    const auto piece = pieces[i];
    if (piece.size && !piece.data)
      return Status::InvalidSequence;
    if (piece.size > ~0UL - length)
      return Status::NoSpace;
    length += piece.size;
  }
  auto *allocation = allocate(length);
  if (!allocation)
    return Status::NoMemory;
  Writer writer(*allocation);
  for (unsigned i = 0; i < count; ++i)
    writer.append(pieces[i].data, pieces[i].size);
  writer.append("", 1);
  out = reinterpret_cast<Handle>(allocation);
  return Status::Ok;
}

Status copy_bytes(const char *text, unsigned long limit, Handle &out)
{
  unsigned long size = 0;
  while (text && size < limit && text[size])
    ++size;
  return create(Encoding::Bytes, {text, size}, out);
}

Handle retain(Handle handle)
{
  if (!handle)
    return nullptr;
  auto &count = record(handle)->references;
  unsigned old = __atomic_load_n(&count, __ATOMIC_RELAXED);
  do
  {
    if (old == ~0U)
      return nullptr;
  } while (!__atomic_compare_exchange_n(&count, &old, old + 1, true,
                                         __ATOMIC_RELAXED, __ATOMIC_RELAXED));
  return handle;
}

void release(Handle handle)
{
  if (handle && __atomic_sub_fetch(&record(handle)->references, 1, __ATOMIC_ACQ_REL) == 0)
    destroy(record(handle));
}

unsigned long size(Handle handle)
{
  return handle ? record(handle)->size : 0;
}

View view(Handle handle, unsigned long offset)
{
  if (!handle || offset > size(handle))
    return {"", 0};
  const auto *allocation = record(handle);
  auto remaining = allocation->size - offset;
  if (!allocation->paged || offset < First)
  {
    if (allocation->paged && remaining > First - offset)
      remaining = First - offset;
    return {reinterpret_cast<const char *>(allocation + 1) + offset, remaining};
  }

  offset -= First;
  auto *chunk = allocation->continuation;
  while (offset >= Following)
  {
    offset -= Following;
    chunk = chunk->next;
  }
  if (remaining > Following - offset)
    remaining = Following - offset;
  return {reinterpret_cast<const char *>(chunk + 1) + offset, remaining};
}

Result transcode(Encoding from, View input, Encoding to, char *output, unsigned long capacity)
{
  if (!xv::routes::drivers_charset_available.send(from) ||
      !xv::routes::drivers_charset_available.send(to))
    return {Status::InvalidEncoding, 0};
  if (input.size && !input.data)
    return {Status::InvalidSequence, 0};
  const auto size = convert(from, input, to, nullptr);
  if (size.status != Status::Ok || !output)
    return size;
  if (size.size > capacity)
    return {Status::NoSpace, size.size};
  if (!size.size)
    return size;
  // The second pass writes into a distinct buffer. Reject overlap before writing.
  const auto source = reinterpret_cast<unsigned long>(input.data);
  const auto destination = reinterpret_cast<unsigned long>(output);
  if ((source <= destination && destination - source < input.size) ||
      (destination < source && source - destination < size.size))
    return {Status::InvalidSequence, 0};
  Writer writer(output, size.size);
  return convert(from, input, to, &writer);
}
}
