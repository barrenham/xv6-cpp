module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/io/block.h"
#include "kernel/io/fs_service.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/volume.h"
module xv.fs;
import xv.kernel_services;
import xv.device_routes;
import xv.routes;
import :file;
import :platform;

namespace xv::fs
{
namespace
{
// A descriptor is the capability. The supervisor receives the boot disk;
// authorized resource holders may claim optional disks. Fork shares the
// offset, lock and exclusive lease until the last descriptor closes.
class BootDisk final : public xv::io::IoObject, public xv::io::DeviceControl
{
public:

  BootDisk(BlockCache &cache, xv::volume::Lease lease)
      : cache_(cache), lease_(lease)
  {
    lock_.init("boot block descriptor");
  }

  int read(xv::io::Buffer buffer, int count) override
  {
    xv::sync::ScopedLock guard(lock_);
    return transfer(buffer, count, false, true, offset_);
  }

  int write(xv::io::Buffer buffer, int count) override
  {
    xv::sync::ScopedLock guard(lock_);
    return transfer(buffer, count, true, true, offset_);
  }

  int transfer_resident(unsigned long offset, void *data, unsigned count, bool writing)
  {
    xv::sync::ScopedLock guard(lock_);
    return transfer({reinterpret_cast<unsigned long>(data)}, count, writing, false, offset);
  }

  long seek(long delta, int origin) override
  {
    xv::sync::ScopedLock guard(lock_);
    if (origin < SEEK_SET || origin > SEEK_END) return -1;
    unsigned long capacity = lease_.sectors * xv::volume::SectorSize;
    long base = origin == SEEK_SET ? 0 : origin == SEEK_CUR ? offset_ : capacity;
    if (delta < -base || delta > long(capacity) - base) return -1;
    offset_ = base + delta;
    return offset_;
  }

  unsigned long position() const override
  {
    return __atomic_load_n(&offset_, __ATOMIC_RELAXED);
  }

  int sync() override
  {
    xv::sync::ScopedLock guard(lock_);
    return xv::routes::volume_flush.send(lease_.id) ? 0 : -EIO;
  }

  int stat(xv::io::Metadata &value) override
  {
    value = {};
    value.type = T_BLOCK;
    value.size = lease_.sectors * xv::volume::SectorSize;
    value.mode = 0600;
    value.nlink = 1;
    return 0;
  }

  unsigned poll(xv::sync::PollTable *) override
  {
    return POLLIN | (lease_.writable ? POLLOUT : 0);
  }

  int ioctl(unsigned request, xv::io::Buffer argument) override
  {
    if (request == FS_SERVICE_EPOCH_SECONDS)
    {
      unsigned long seconds = xv::routes::drivers_realtime_seconds.send();
      return detail::copy_out(true, argument.address, &seconds, sizeof(seconds));
    }
    if (request == BLKGETSIZE64)
    {
      unsigned long bytes = lease_.sectors * xv::volume::SectorSize;
      return detail::copy_out(true, argument.address, &bytes, sizeof(bytes));
    }
    int value;
    if (request == BLKSSZGET) value = 512;
    else if (request == BLKROGET) value = !lease_.writable;
    else return -1;
    return detail::copy_out(true, argument.address, &value, sizeof(value));
  }

  xv::io::Capability *capability(xv::io::CapabilityId id) override
  {
    return id == xv::io::DeviceControl::Id
               ? static_cast<xv::io::DeviceControl *>(this) : nullptr;
  }

  void close() override
  {
    xv::routes::volume_release.send(lease_.id);
    this->~BootDisk();
    detail::free_page(this);
  }

private:

  int transfer(xv::io::Buffer buffer, int count, bool writing, bool user, unsigned long &offset)
  {
    if (count < 0 || (writing && !lease_.writable)) return -1;
    if (!count) return 0;
    unsigned long capacity = lease_.sectors * xv::volume::SectorSize;
    if (offset >= capacity) return writing ? -1 : 0;
    if (unsigned(count) > capacity - offset) count = capacity - offset;
    unsigned done = 0;
    while (done < unsigned(count))
    {
      unsigned at = offset % BlockSize;
      unsigned take = BlockSize - at;
      if (take > unsigned(count) - done) take = count - done;
      // Copy the whole proposed modification before publishing any bytes.
      if (writing && detail::copy_in(scratch_, user, buffer.address + done, take) < 0)
        return done ? int(done) : -1;
      const unsigned long start = offset - at;
      const bool tail = capacity - start < BlockSize;
      BlockHandle block;
      if (tail)
      {
        if (!xv::routes::volume_transfer.send(lease_.id, false, start / xv::volume::SectorSize,
                                               tail_, sizeof(tail_)))
          return done ? int(done) : -EIO;
      }
      else
        block = cache_.read(lease_.id, start / BlockSize);
      auto *bytes = tail ? tail_ : block->bytes();
      if (writing)
      {
        detail::move(bytes + at, scratch_, take);
        if (!tail)
          cache_.write(*block);
        else if (!xv::routes::volume_transfer.send(lease_.id, true, start / xv::volume::SectorSize,
                                                    tail_, sizeof(tail_)))
          return done ? int(done) : -EIO;
      }
      else if (detail::copy_out(user, buffer.address + done,
                                bytes + at, take) < 0)
        return done ? int(done) : -1;
      done += take;
      __atomic_store_n(&offset, offset + take, __ATOMIC_RELAXED);
    }
    return done;
  }

  BlockCache &cache_;
  const xv::volume::Lease lease_;
  xv::sync::SleepLock lock_;
  unsigned long offset_ = 0;
  unsigned char scratch_[BlockSize]{};
  alignas(unsigned long) unsigned char tail_[xv::volume::SectorSize]{};
};
} // namespace

int open_storage(const char *source, File *&file)
{
  file = nullptr;
  xv::volume::Lease lease;
  const int error = xv::routes::volume_acquire.send(source, lease);
  if (error < 0)
    return error;
  if (lease.sectors > 0x100000000UL * (BlockSize / xv::volume::SectorSize))
  {
    xv::routes::volume_release.send(lease.id);
    return -EINVAL;
  }
  auto *opened = files().allocate();
  if (!opened)
  {
    xv::routes::volume_release.send(lease.id);
    return -ENFILE;
  }
  auto *page = detail::allocate_page();
  if (!page)
  {
    files().release(opened);
    xv::routes::volume_release.send(lease.id);
    return -ENOMEM;
  }
  static_assert(sizeof(BootDisk) <= 4096);
  auto *object = new (page) BootDisk(cache(), lease);
  files().bind_object(*opened, *object, false, true, lease.writable);
  file = opened;
  return 0;
}

File *create_boot_disk(unsigned index)
{
  xv::volume::Info info;
  File *file = nullptr;
  if (index <= 32767 / 16 && xv::routes::volume_lookup_device.send(8, index * 16, info))
    open_storage(info.name, file);
  return file;
}

int transfer_resident_disk(File &file, unsigned long offset, void *data,
                           unsigned count, bool writing)
{
  return static_cast<BootDisk *>(files().object(&file))->transfer_resident(offset, data, count, writing);
}
} // namespace xv::fs
