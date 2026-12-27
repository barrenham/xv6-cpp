module;
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/characters.h"
#include "kernel/core/support/placement_new.hpp"
module xv.ipc;
import xv.vm_types;
import xv.memory_routes;
import xv.kernel_services;
import xv.routes;
import xv.runtime;

namespace xv::ipc
{
namespace
{
constexpr unsigned PageBytes = 4096;
constexpr unsigned long ObjectMaxBytes = ~0U;
constexpr unsigned Names = 32;

struct PageBlock
{
  static constexpr unsigned Slots = (PageBytes - sizeof(PageBlock *)) / sizeof(void *);
  PageBlock *next = nullptr;
  void *frames[Slots]{};
};
static_assert(sizeof(PageBlock) <= PageBytes);

struct Object
{
  xv::sync::SpinLock lock;
  xv::sync::SleepLock resize_lock;
  PageBlock *pages = nullptr;

  void **page_slot(unsigned index) const
  {
    auto *block = pages;
    for (unsigned skip = index / PageBlock::Slots; block && skip; --skip)
      block = block->next;
    return block ? &block->frames[index % PageBlock::Slots] : nullptr;
  }

  void *page(unsigned index) const { return *page_slot(index); }

  unsigned allocated = 0, bytes = 0;
  unsigned references = 0, uid = 0, gid = 0, mode = 0;
  bool linked = true;
  xv::characters::Handle name = nullptr;
};

static_assert(sizeof(Object) <= PageBytes);
constinit xv::sync::SpinLock names_lock;
Object *objects[Names]{};
unsigned initialized = 0;

void
initialize() {
  unsigned expected = 0;
  if (__atomic_compare_exchange_n(&initialized, &expected, 1U, false, __ATOMIC_ACQ_REL,
                                  __ATOMIC_ACQUIRE))
  {
    names_lock.init("POSIX shared memory names");
    __atomic_store_n(&initialized, 2U, __ATOMIC_RELEASE);
  }
  while (__atomic_load_n(&initialized, __ATOMIC_ACQUIRE) != 2)
  {
  }
}

void
release(Object *object) {
  names_lock.acquire();
  bool last = --object->references == 0;
  names_lock.release();
  if (last)
  {
    while (auto *block = object->pages)
    {
      object->pages = block->next;
      for (auto *frame : block->frames)
        if (frame)
          xv::routes::memory_release_page.send(frame);
      xv::routes::memory_free_page.send(block, 0);
    }
    xv::routes::characters_release.send(object->name);
    object->~Object();
    xv::routes::memory_free_page.send(object, 0);
  }
}

int
resize(Object &object, unsigned bytes) {
  const unsigned needed = (static_cast<unsigned long>(bytes) + PageBytes - 1) / PageBytes;
  unsigned allocated = object.allocated;
  auto **extension = &object.pages;
  while (*extension)
    extension = &(*extension)->next;
  auto **tail = extension;
  while (allocated < needed)
  {
    auto **slot = object.page_slot(allocated);
    if (!slot)
    {
      auto *storage = xv::routes::memory_allocate_page.send(0);
      if (!storage)
        break;
      auto *block = new (storage) PageBlock{};
      *tail = block;
      tail = &block->next;
      slot = &block->frames[0];
    }
    auto *frame = xv::routes::memory_allocate_page.send(0);
    if (!frame)
      break;
    xv::runtime::fill(frame, 0, PageBytes);
    *slot = frame;
    ++allocated;
  }
  if (allocated < needed)
  {
    while (allocated > object.allocated)
    {
      auto **slot = object.page_slot(--allocated);
      xv::routes::memory_release_page.send(*slot);
      *slot = nullptr;
    }
    while (auto *block = *extension)
    {
      *extension = block->next;
      xv::routes::memory_free_page.send(block, 0);
    }
    return -ENOMEM;
  }
  object.allocated = allocated;
  // Keep high-water pages until the object dies: existing mappings retain
  // their frames across shrink/grow, and newly exposed bytes are always zero.
  if (bytes < object.bytes)
  {
    unsigned long offset = bytes;
    while (offset < static_cast<unsigned long>(object.allocated) * PageBytes)
    {
      unsigned take = PageBytes - offset % PageBytes;
      xv::runtime::fill(static_cast<unsigned char *>(object.page(offset / PageBytes)) +
                            offset % PageBytes,
                        0, take);
      offset += take;
    }
  }
  else if (bytes > object.bytes)
  {
    // Stores in the mapped partial EOF page must not become file contents
    // merely because a later truncate grows the object into that padding.
    unsigned offset = object.bytes;
    while (offset < bytes)
    {
      unsigned take = PageBytes - offset % PageBytes;
      if (take > bytes - offset)
      {
        take = bytes - offset;
      }
      xv::runtime::fill(static_cast<unsigned char *>(object.page(offset / PageBytes)) +
                            offset % PageBytes,
                        0, take);
      offset += take;
    }
  }
  __atomic_store_n(&object.bytes, bytes, __ATOMIC_RELEASE);
  return 0;
}

int
resize_object(Object &object, unsigned bytes) {
  xv::sync::ScopedLock serialize(object.resize_lock);
  bool shrunk;
  int result;
  {
    xv::sync::ScopedLock guard(object.lock);
    shrunk = bytes < object.bytes;
    result = resize(object, bytes);
  }
  if (!result && shrunk)
  {
    // Publish EOF first, then wait for every hart using the old length. No
    // object spin lock is held while other processes refresh their mappings.
    xv::routes::process_synchronize_file_mappings.send();
  }
  return result;
}

class Mapping final : public xv::memory::MappingBacking
{
public:

  Mapping(Object &object, unsigned long offset) : object_(object), offset_(offset) {
    xv::sync::ScopedLock guard(names_lock);
    ++object_.references;
  }

  MappingBacking *
  retain() override {
    __atomic_add_fetch(&references_, 1U, __ATOMIC_RELAXED);
    return this;
  }

  void
  release() override {
    if (__atomic_sub_fetch(&references_, 1U, __ATOMIC_ACQ_REL))
    {
      return;
    }
    auto *object = &object_;
    this->~Mapping();
    xv::routes::memory_free_page.send(this, 0);
    ipc::release(object);
  }

  int
  enable_write() override {
    return 0;
  }

  int
  synchronize() override {
    return 0;
  }

  bool
  blocking_load() const override {
    return false;
  }

  bool
  demand_paged() const override {
    return true;
  }

  unsigned long
  length() const override {
    auto bytes = __atomic_load_n(&object_.bytes, __ATOMIC_ACQUIRE);
    auto start = static_cast<unsigned long>(offset_) * PageBytes;
    return bytes > start ? bytes - start : 0;
  }

  bool loads_pinned() const override { return false; }

  bool
  page_available(unsigned index) const override {
    return static_cast<unsigned long>(index) * PageBytes < length();
  }

  void *
  page(unsigned index) const override {
    // Resize publishes newly initialized pages before length. High-water
    // frames remain owned by the object until its last FD/mapping is released.
    return page_available(index) ? object_.page(offset_ + index) : nullptr;
  }

  void *
  load_page(unsigned index, int &error) override {
    auto *frame = page(index);
    error = frame ? 0 : -EINVAL;
    return frame;
  }

private:

  Object &object_;
  unsigned long offset_;
  unsigned references_ = 1;
};

static_assert(sizeof(Mapping) <= PageBytes);

class View final : public xv::io::IoObject, public SharedMemory
{
public:

  explicit View(Object &object, bool writable) : object_(object), writable_(writable) {
    position_lock_.init_single_waiter("shared object offset");
  }

  xv::io::Capability *
  capability(xv::io::CapabilityId id) override {
    return id == SharedMemory::Id ? static_cast<SharedMemory *>(this) : nullptr;
  }

  bool
  writable() const override {
    return writable_;
  }

  unsigned long
  length() const override {
    return __atomic_load_n(&object_.bytes, __ATOMIC_ACQUIRE);
  }

  xv::memory::MappingBacking *
  mapping(unsigned long offset) override {
    auto *memory = xv::routes::memory_allocate_page.send(0);
    return memory ? new (memory) Mapping(object_, offset) : nullptr;
  }

  unsigned long
  position() const override {
    return __atomic_load_n(&position_, __ATOMIC_ACQUIRE);
  }

  int
  resize(unsigned bytes) override {
    if (!writable_)
    {
      return -EBADF;
    }
    return resize_object(object_, bytes);
  }

  int
  pin(unsigned offset, unsigned count, void **pages) override {
    xv::sync::ScopedLock guard(object_.lock);
    unsigned available = (static_cast<unsigned long>(object_.bytes) + PageBytes - 1) / PageBytes;
    if (!count || offset > available || count > available - offset)
    {
      return -EINVAL;
    }
    for (unsigned i = 0; i < count; ++i)
    {
      pages[i] = object_.page(offset + i);
      xv::routes::memory_retain_page.send(pages[i]);
    }
    return 0;
  }

  int
  copy(unsigned long offset, void *buffer, unsigned count, bool user,
       bool writing) override {
    if (writing && !writable_)
    {
      return -EBADF;
    }
    {
      xv::sync::ScopedLock guard(object_.lock);
      if (offset > object_.bytes || count > object_.bytes - offset)
      {
        return -EINVAL;
      }
    }
    unsigned done = 0;
    while (done < count)
    {
      object_.lock.acquire();
      unsigned at = offset + done;
      if (at >= object_.bytes)
      {
        object_.lock.release();
        return done ? int(done) : -EINVAL;
      }
      unsigned take = PageBytes - at % PageBytes;
      if (take > count - done)
      {
        take = count - done;
      }
      if (take > object_.bytes - at)
      {
        take = object_.bytes - at;
      }
      auto *page = object_.page(at / PageBytes);
      xv::routes::memory_retain_page.send(page);
      object_.lock.release();
      auto *physical = static_cast<unsigned char *>(page) + at % PageBytes;
      auto address = reinterpret_cast<unsigned long>(buffer) + done;
      int result = writing ? xv::routes::process_copy_in.send(physical, user, address, take)
                           : xv::routes::process_copy_out.send(user, address, physical, take);
      xv::routes::memory_release_page.send(page);
      if (result < 0)
      {
        return done ? int(done) : -EFAULT;
      }
      done += take;
    }
    return done;
  }

  int
  read(xv::io::Buffer buffer, int count) override {
    if (count < 0)
    {
      return -EINVAL;
    }
    xv::sync::ScopedLock guard(position_lock_);
    auto bytes = length();
    if (position_ >= bytes)
    {
      return 0;
    }
    if (unsigned(count) > bytes - position_)
    {
      count = bytes - position_;
    }
    int done =
        copy(position_, reinterpret_cast<void *>(buffer.address), count, true, false);
    if (done > 0)
    {
      __atomic_fetch_add(&position_, unsigned(done), __ATOMIC_RELEASE);
    }
    return done;
  }

  int
  write(xv::io::Buffer buffer, int count) override {
    if (count < 0)
    {
      return -EINVAL;
    }
    if (!writable_)
    {
      return -EBADF;
    }
    xv::sync::ScopedLock guard(position_lock_);
    if (position_ > ObjectMaxBytes ||
        unsigned(count) > ObjectMaxBytes - position_)
    {
      return -EFBIG;
    }
    if (position_ + count > length())
    {
      int error = resize(position_ + count);
      if (error < 0)
      {
        return error;
      }
    }
    int done =
        copy(position_, reinterpret_cast<void *>(buffer.address), count, true, true);
    if (done > 0)
    {
      __atomic_fetch_add(&position_, unsigned(done), __ATOMIC_RELEASE);
    }
    return done;
  }

  long
  seek(long delta, int origin) override {
    xv::sync::ScopedLock guard(position_lock_);
    if (origin < SEEK_SET || origin > SEEK_END)
    {
      return -EINVAL;
    }
    long start = origin == SEEK_SET   ? 0
                 : origin == SEEK_CUR ? long(position_)
                                      : long(length());
    if (delta < -start || delta > long(ObjectMaxBytes) - start)
    {
      return -EINVAL;
    }
    __atomic_store_n(&position_, start + delta, __ATOMIC_RELEASE);
    return start + delta;
  }

  unsigned
  poll(xv::sync::PollTable *) override {
    return POLLIN | (writable_ ? POLLOUT : 0);
  }

  int
  sync() override {
    return 0;
  }

  int
  stat(xv::io::Metadata &value) override {
    xv::sync::ScopedLock guard(object_.lock);
    value = {};
    value.type = static_cast<short>(xv::io::MetadataKind::Regular);
    value.nlink = __atomic_load_n(&object_.linked, __ATOMIC_ACQUIRE) ? 1 : 0;
    value.size = object_.bytes;
    value.uid = object_.uid;
    value.gid = object_.gid;
    value.mode = object_.mode;
    return 0;
  }

  void
  close() override {
    auto *object = &object_;
    this->~View();
    xv::routes::memory_free_page.send(this, 0);
    release(object);
  }

private:

  Object &object_;
  bool writable_;
  unsigned long position_ = 0;
  xv::sync::SleepLock position_lock_;
};

static_assert(sizeof(View) <= PageBytes);

bool
valid_name(const char *name) {
  if (name[0] != '/' || !name[1])
  {
    return false;
  }
  for (unsigned i = 1; name[i]; ++i)
  {
    if (name[i] == '/')
    {
      return false;
    }
  }
  return true;
}
} // namespace

xv::io::IoObject *
shared_open(const char *name, unsigned flags, unsigned mode, int &error) {
  error = -EINVAL;
  if (!valid_name(name) ||
      (flags & ~(O_ACCMODE | O_CREAT | O_EXCL | O_TRUNC | O_CLOEXEC)) ||
      ((flags & O_ACCMODE) != O_RDONLY && (flags & O_ACCMODE) != O_RDWR))
  {
    return nullptr;
  }
  bool writable = (flags & O_ACCMODE) == O_RDWR;
  if ((flags & O_TRUNC) && !writable)
  {
    return nullptr;
  }
  initialize();
  auto credentials = xv::routes::process_credentials_snapshot.send();
  xv::characters::Handle pending_name = nullptr;
  if (flags & O_CREAT)
    xv::routes::characters_copy_bytes.send(name, 256, pending_name);
  names_lock.acquire();
  Object *object = nullptr;
  unsigned slot = Names;
  for (unsigned i = 0; i < Names; ++i)
  {
    if (objects[i] && !xv::runtime::compare_text(xv::routes::characters_view.send(objects[i]->name, 0).data, name, 256))
    {
      object = objects[i];
    }
    if (!objects[i] && slot == Names)
    {
      slot = i;
    }
  }
  if (object)
  {
    if ((flags & (O_CREAT | O_EXCL)) == (O_CREAT | O_EXCL))
    {
      error = -EEXIST;
    }
    else
    {
      bool group = object->gid == credentials.effective_gid;
      for (unsigned i = 0; i < credentials.group_count; ++i)
      {
        group |= object->gid == credentials.groups[i];
      }
      unsigned shift = object->uid == credentials.effective_uid ? 6 : group ? 3 : 0;
      unsigned requested = writable ? 6 : 4;
      if (credentials.effective_uid &&
          (((object->mode >> shift) & requested) != requested))
      {
        error = -EACCES;
      }
      else
      {
        ++object->references;
        error = 0;
      }
    }
    if (error)
    {
      object = nullptr;
    }
  }
  else if (!(flags & O_CREAT))
  {
    error = -ENOENT;
  }
  else if (slot == Names)
  {
    error = -ENOSPC;
  }
  else if (!pending_name)
  {
    error = -ENOMEM;
  }
  else
  {
    void *memory = xv::routes::memory_allocate_page.send(0);
    if (!memory)
    {
      error = -ENOMEM;
    }
    else
    {
      object = new (memory) Object;
      object->lock.init("shared object pages");
      object->resize_lock.init("shared object resize");
      object->uid = credentials.effective_uid;
      object->gid = credentials.effective_gid;
      object->mode = mode & 0777 & ~credentials.mask;
      object->references = 2; // name plus this open view
      object->name = pending_name;
      pending_name = nullptr;
      objects[slot] = object;
      error = 0;
    }
  }
  names_lock.release();
  xv::routes::characters_release.send(pending_name);
  if (!object)
  {
    return nullptr;
  }
  if (flags & O_TRUNC)
  {
    resize_object(*object, 0);
  }
  void *page = xv::routes::memory_allocate_page.send(0);
  if (!page)
  {
    release(object);
    error = -ENOMEM;
    return nullptr;
  }
  return new (page) View(*object, writable);
}

int
shared_unlink(const char *name) {
  if (!valid_name(name))
  {
    return -EINVAL;
  }
  initialize();
  auto uid = xv::routes::process_credentials_snapshot.send().effective_uid;
  names_lock.acquire();
  Object *object = nullptr;
  for (unsigned i = 0; i < Names; ++i)
  {
    if (objects[i] && !xv::runtime::compare_text(xv::routes::characters_view.send(objects[i]->name, 0).data, name, 256))
    {
      object = objects[i];
      if (uid && object->uid != uid)
      {
        names_lock.release();
        return -EACCES;
      }
      objects[i] = nullptr;
      __atomic_store_n(&object->linked, false, __ATOMIC_RELEASE);
      break;
    }
  }
  names_lock.release();
  if (!object)
  {
    return -ENOENT;
  }
  release(object);
  return 0;
}
} // namespace xv::ipc
