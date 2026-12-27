module;
#include "kernel/io/filesystem_types.h"
#include "kernel/core/support/flow.h"
#include "kernel/core/support/placement_new.hpp"

module xv.fs;

import :descriptor_platform;
import :descriptor_table;

namespace xv::fs
{

namespace flow = xv::flow;

struct DescriptorTable::DuplicateFlow
{
  struct Context
  {
    DescriptorTable &owner;
    int descriptor;
    xv::fs::File *reference = nullptr;
    int result = -1;
  };

  static void lookup(Context &c) noexcept
  {
    c.reference = c.owner.retain(c.descriptor);
  }

  static bool found(Context &c) noexcept
  {
    return c.reference != nullptr;
  }

  static void install(Context &c) noexcept
  {
    c.result = c.owner.install(c.reference);
  }

  static bool installed(Context &c) noexcept
  {
    return c.result >= 0;
  }

  static void rollback(Context &c) noexcept
  {
    detail::release_file(c.reference);
  }
  struct Lookup;
  struct Install;
  struct Rollback;
  using Graph = flow::graph<
      Lookup, flow::types<flow::node<Lookup, flow::action<&lookup>,
                                     flow::branch<flow::condition<&found>,
                                                  flow::go<Install>, flow::stop>>,
                          flow::node<Install, flow::action<&install>,
                                     flow::branch<flow::condition<&installed>,
                                                  flow::stop, flow::go<Rollback>>>,
                          flow::node<Rollback, flow::action<&rollback>, flow::stop>>>;
};

DescriptorTable::Block *DescriptorTable::allocate_block()
{
  auto *storage = detail::allocate_descriptor_block(sizeof(Block), alignof(Block));
  return storage ? new (storage) Block{} : nullptr;
}

void DescriptorTable::free_block(Block *block)
{
  block->~Block();
  detail::free_descriptor_block(block);
}

void DescriptorTable::release_entries(Block &block)
{
  for (const auto &entry : block.entries)
    if (entry.file)
      detail::release_file(entry.file);
}

DescriptorTable::Block **DescriptorTable::find_block_link(unsigned base)
{
  auto **link = &first_.next;
  while (*link && (*link)->base < base)
    link = &(*link)->next;
  return link;
}

const DescriptorTable::Entry *DescriptorTable::find_entry(int descriptor) const
{
  if (descriptor < 0)
    return nullptr;
  const unsigned base = unsigned(descriptor) / SlotsPerBlock * SlotsPerBlock;
  auto *block = &first_;
  while (block && block->base < base)
    block = block->next;
  return block && block->base == base ? &block->entries[unsigned(descriptor) - base] : nullptr;
}

DescriptorTable::Entry *DescriptorTable::find_entry(int descriptor)
{
  return const_cast<Entry *>(static_cast<const DescriptorTable &>(*this).find_entry(descriptor));
}

File *DescriptorTable::get(int descriptor) const
{
  xv::sync::ScopedLock guard(lock_);
  auto *entry = find_entry(descriptor);
  return entry ? entry->file : nullptr;
}

File *DescriptorTable::retain(int descriptor) const
{
  xv::sync::ScopedLock guard(lock_);
  auto *entry = find_entry(descriptor);
  return entry && entry->file ? detail::retain_file(entry->file) : nullptr;
}

int DescriptorTable::install(File *owned, unsigned flags, int minimum, unsigned long *generation)
{
  if (!owned || (flags & ~1U) || minimum < 0)
    return -1;

  Block *spare = nullptr;
  bool allocation_failed = false;
  for (;;)
  {
    lock_.acquire();
    unsigned descriptor = minimum;
    auto *block = &first_;
    auto **link = &first_.next;
    while (descriptor <= __INT_MAX__ && next_generation_ != ~0UL)
    {
      const unsigned base = descriptor / SlotsPerBlock * SlotsPerBlock;
      if (base)
      {
        while (*link && (*link)->base < base)
          link = &(*link)->next;
        block = *link;
        if (!block || block->base != base)
        {
          if (!spare)
            break;
          spare->base = base;
          spare->next = *link;
          block = *link = spare;
          spare = nullptr;
        }
      }
      if (block->used < SlotsPerBlock)
      {
        for (; descriptor - base < SlotsPerBlock; ++descriptor)
        {
          auto &entry = block->entries[descriptor - base];
          if (entry.file)
            continue;
          entry = {owned, ++next_generation_, flags};
          ++block->used;
          if (generation)
            *generation = entry.generation;
          lock_.release();
          if (spare)
            free_block(spare);
          return int(descriptor);
        }
      }
      descriptor = base + SlotsPerBlock;
    }
    const bool exhausted = descriptor > __INT_MAX__ || next_generation_ == ~0UL;
    lock_.release();
    if (exhausted || allocation_failed)
    {
      if (spare)
        free_block(spare);
      return -1;
    }
    spare = allocate_block();
    allocation_failed = !spare;
  }
}

File *DescriptorTable::take(int descriptor, unsigned long generation)
{
  if (descriptor < 0)
    return nullptr;
  const unsigned base = unsigned(descriptor) / SlotsPerBlock * SlotsPerBlock;
  lock_.acquire();
  auto **link = base ? find_block_link(base) : nullptr;
  auto *block = link ? *link : &first_;
  File *owned = nullptr;
  Block *empty = nullptr;
  if (block && block->base == base)
  {
    auto &entry = block->entries[unsigned(descriptor) - base];
    if (entry.file && (!generation || entry.generation == generation))
    {
      owned = entry.file;
      entry = {};
      if (!--block->used && link)
      {
        *link = block->next;
        empty = block;
      }
    }
  }
  lock_.release();
  if (empty)
    free_block(empty);
  return owned;
}

bool DescriptorTable::close(int descriptor, unsigned long generation)
{
  auto *owned = take(descriptor, generation);
  if (!owned)
    return false;
  detail::release_file(owned);
  return true;
}

int DescriptorTable::duplicate(int descriptor)
{
  DuplicateFlow::Context context{*this, descriptor};
  (void)DuplicateFlow::Graph::run<0>(context);
  return context.result;
}

void DescriptorTable::close_all()
{
  lock_.acquire();
  Block retired = first_;
  first_ = {};
  lock_.release();
  release_entries(retired);
  while (auto *block = retired.next)
  {
    retired.next = block->next;
    release_entries(*block);
    free_block(block);
  }
}

bool DescriptorTable::inherit_from(const DescriptorTable &parent)
{
  // The child is unpublished until its resource inheritance succeeds.
  if (this == &parent || first_.used || first_.next)
    detail::resource_fail("descriptor table: invalid inheritance");

  Block *spares = nullptr;
  unsigned reserved = 0;
  bool copied = false;
  for (;;)
  {
    parent.lock_.acquire();
    unsigned blocks = 0;
    unsigned entries = parent.first_.used;
    for (auto *source = parent.first_.next; source; source = source->next)
    {
      ++blocks;
      entries += source->used;
    }
    if (entries > ~0UL - next_generation_)
    {
      parent.lock_.release();
      break;
    }
    if (blocks <= reserved)
    {
      auto *destination = &first_;
      for (auto *source = &parent.first_; source; source = source->next)
      {
        destination->base = source->base;
        destination->used = source->used;
        for (unsigned i = 0; i < SlotsPerBlock; ++i)
        {
          const auto &entry = source->entries[i];
          if (entry.file)
            destination->entries[i] = {detail::retain_file(entry.file), ++next_generation_, entry.flags};
        }
        if (source->next)
        {
          destination->next = spares;
          spares = spares->next;
          destination = destination->next;
          destination->next = nullptr;
        }
      }
      parent.lock_.release();
      copied = true;
      break;
    }
    parent.lock_.release();
    while (reserved < blocks)
    {
      auto *spare = allocate_block();
      if (!spare)
        break;
      spare->next = spares;
      spares = spare;
      ++reserved;
    }
    if (reserved < blocks)
      break;
  }
  while (spares)
  {
    auto *block = spares;
    spares = block->next;
    free_block(block);
  }
  return copied;
}

unsigned DescriptorTable::inspect(DescriptorVisitor visitor, void *context) const
{
  xv::sync::ScopedLock guard(lock_);
  unsigned count = 0;
  for (auto *block = &first_; block; block = block->next)
    for (unsigned i = 0; i < SlotsPerBlock; ++i)
    {
      FileInfo info;
      if (block->entries[i].file && detail::file_info(block->entries[i].file, info))
      {
        if (visitor)
          visitor(context, block->base + i, info);
        ++count;
      }
    }
  return count;
}

xv::fs::Inode *WorkingDirectory::duplicate() const
{
  xv::sync::ScopedLock guard(lock_);
  return directory_ ? detail::retain_inode(directory_) : nullptr;
}

void WorkingDirectory::replace(xv::fs::Inode *owned)
{
  lock_.acquire();
  auto *old = directory_;
  directory_ = owned;
  lock_.release();
  if (old)
  {
    detail::release_inode(old);
  }
}

void WorkingDirectory::clear()
{
  replace(nullptr);
}

void WorkingDirectory::inherit_from(const WorkingDirectory &parent)
{
  if (this == &parent)
  {
    detail::resource_fail("working directory: self inheritance");
  }
  auto *reference = parent.duplicate();
  lock_.acquire();
  if (directory_)
  {
    detail::resource_fail("working directory: child is not empty");
  }
  directory_ = reference;
  lock_.release();
}
} // namespace xv::fs

namespace xv::fs
{
int DescriptorTable::flags(int descriptor) const
{
  xv::sync::ScopedLock guard(lock_);
  auto *entry = find_entry(descriptor);
  return entry && entry->file ? int(entry->flags) : -1;
}

int DescriptorTable::flags(int descriptor, unsigned value)
{
  xv::sync::ScopedLock guard(lock_);
  auto *entry = find_entry(descriptor);
  if (!entry || !entry->file || (value & ~1U))
    return -1;
  entry->flags = value;
  return 0;
}

void DescriptorTable::close_on_exec()
{
  unsigned base = 0;
  do
  {
    File *retired[SlotsPerBlock];
    unsigned count = 0;
    lock_.acquire();
    auto **link = base ? find_block_link(base) : nullptr;
    auto *block = link ? *link : &first_;
    Block *empty = nullptr;
    if (block)
    {
      for (auto &entry : block->entries)
      {
        if (!entry.file || !entry.flags)
          continue;
        retired[count++] = entry.file;
        entry = {};
      }
      block->used -= count;
      base = block->next ? block->next->base : 0;
      if (!block->used && link)
      {
        *link = block->next;
        empty = block;
      }
    }
    else
      base = 0;
    lock_.release();
    for (unsigned i = 0; i < count; ++i)
      detail::release_file(retired[i]);
    if (empty)
      free_block(empty);
  } while (base);
}
} // namespace xv::fs
