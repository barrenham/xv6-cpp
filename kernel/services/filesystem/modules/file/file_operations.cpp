module;
#include "kernel/io/driver_types.h"
#include "kernel/core/support/types.h"
#include "kernel/core/support/param.h"
#include "kernel/io/legacy_dirent.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "kernel/io/block.h"
#include "kernel/io/volume.h"
#include "kernel/io/fs_control.h"
#include "kernel/io/dirent.h"
module xv.fs;
import xv.device_routes;
import xv.routes;
import :inode_backend_flow;
import :platform;
import :operations;

namespace xv::fs
{
int
InodeBackend::filesystem_control(unsigned long address, unsigned access) {
  LockedInode guard(node_->owner(), *node_);
  return node_->owner().control(node_, address, access);
}

int
InodeBackend::getdents64(xv::io::Buffer destination, int count) {
  xv::sync::ScopedLock offset_guard(offset_lock_);
  LockedInode guard(node_->owner(), *node_);
  if (node_->kind() != T_DIR || directory_mode_ == 1 || count < 0)
  {
    return -1;
  }
  if (!count)
  {
    return 0;
  }
  if (count < 24)
  {
    return -1;
  }
  DirectoryFlow::Context context{*this, destination, count};
  (void)DirectoryFlow::Graph::run<0>(context);
  return context.done ? context.done : (context.result == 0 ? 0 : -1);
}

void
InodeBackend::close() {
  {
    filesystem().release(node_);
  }
  this->~InodeBackend();
}

int
InodeBackend::read(xv::io::Buffer destination, int count) {
  xv::sync::ScopedLock offset_guard(offset_lock_);
  ReadLockedInode guard(node_->owner(), *node_);
  if (node_->kind() == T_DIR && directory_mode_ == 2)
  {
    return -1;
  }
  ReadFlow::Context context{*this, destination, count};
  (void)ReadFlow::Graph::run<0>(context);
  if (node_->kind() == T_DIR && context.result > 0)
  {
    directory_mode_ = 1;
  }
  return context.result;
}

int
InodeBackend::write(xv::io::Buffer source, int count) {
  xv::sync::ScopedLock offset_guard(offset_lock_);
  WriteFlow::Context context{{*this}, source, count};
  (void)WriteFlow::Graph::run<0>(context);
  return context.done ? context.done : (count == 0 ? 0 : -1);
}

long
InodeBackend::seek(long offset, int origin) {
  xv::sync::ScopedLock offset_guard(offset_lock_);
  ReadLockedInode guard(node_->owner(), *node_);
  SeekFlow::Context context{*this, offset, origin};
  (void)SeekFlow::Graph::run<0>(context);
  return context.result;
}

int
InodeBackend::resize(unsigned size) {
  LockedInode guard(node_->owner(), *node_);
  ResizeFlow::Context context{{*this}, size};
  (void)ResizeFlow::Graph::run<0>(context);
  return context.result;
}

int
InodeBackend::sync() {
  LockedInode guard(node_->owner(), *node_);
  SyncFlow::Context context{*this};
  (void)SyncFlow::Graph::run<0>(context);
  return context.result;
}

int
InodeBackend::stat(xv::io::Metadata &value) {
  LockedInode guard(node_->owner(), *node_);
  if (node_->owner().status(node_, &value) < 0)
  {
    return -1;
  }
  if (snapshot_)
  {
    value.size = contents_.size();
  }
  return 0;
}

unsigned
InodeBackend::poll(xv::sync::PollTable *) {
  return POLLIN | POLLOUT;
}

void
BlockBackend::close() {
  {
    filesystem().release(node_);
  }
  this->~BlockBackend();
}

int
BlockBackend::read(xv::io::Buffer destination, int count) {
  if (count <= 0)
    return count ? -1 : 0;
  LockedInode guard(node_->owner(), *node_);
  auto offset = position();
  if (offset >= bytes_)
    return 0;
  if (unsigned(count) > bytes_ - offset)
    count = bytes_ - offset;
  auto *page = static_cast<unsigned char *>(detail::allocate_page());
  if (!page)
    return -1;
  int done = 0;
  while (done < count)
  {
    const auto at = offset % xv::volume::SectorSize;
    auto take = xv::volume::SectorSize - at;
    if (take > unsigned(count - done))
      take = count - done;
    if (!xv::routes::volume_read_raw.send(volume_, offset / xv::volume::SectorSize,
                                          page, xv::volume::SectorSize) ||
        detail::copy_out(true, destination.address + done, page + at, take) < 0)
      break;
    offset += take;
    done += take;
  }
  __atomic_store_n(&offset_, offset, __ATOMIC_RELEASE);
  detail::free_page(page);
  return done ? done : -1;
}

int
BlockBackend::write(xv::io::Buffer, int) {
  return -1;
}

long
BlockBackend::seek(long delta, int origin) {
  LockedInode guard(node_->owner(), *node_);
  if (origin < SEEK_SET || origin > SEEK_END)
  {
    return -1;
  }
  long capacity = bytes_;
  long base = origin == SEEK_SET ? 0 : origin == SEEK_CUR ? position() : capacity;
  if (delta < -base || delta > capacity - base)
  {
    return -1;
  }
  auto result = base + delta;
  __atomic_store_n(&offset_, result, __ATOMIC_RELEASE);
  return result;
}

int
BlockBackend::stat(xv::io::Metadata &value) {
  LockedInode guard(node_->owner(), *node_);
  filesystem().stat(node_, &value);
  value.size = bytes_;
  return 0;
}

int
BlockBackend::sync() {
  return xv::routes::volume_flush_raw.send(volume_) ? 0 : -1;
}

unsigned
BlockBackend::poll(xv::sync::PollTable *) {
  return POLLIN;
}

int
BlockBackend::ioctl(unsigned request, xv::io::Buffer argument) {
  if (request == BLKGETSIZE64)
  {
    return detail::copy_out(true, argument.address, &bytes_, sizeof(bytes_));
  }
  int value;
  if (request == BLKSSZGET)
  {
    value = 512;
  }
  else if (request == BLKROGET)
  {
    value = 1;
  }
  else
  {
    return -1;
  }
  return detail::copy_out(true, argument.address, &value, sizeof(value));
}

void
DeviceBackend::close() {
  xv::routes::character_close.send(*session_);
  {
    filesystem().release(node_);
  }
  this->~DeviceBackend();
}

int
DeviceBackend::read(xv::io::Buffer destination, int count) {
  auto *device = session_;
  return device ? xv::routes::character_read.send(*device, {xv::drivers::AddressSpace::User, destination.address,
                                destination.nonblocking},
                               count)
                : -1;
}

int
DeviceBackend::write(xv::io::Buffer source, int count) {
  auto *device = session_;
  return device ? xv::routes::character_write.send(*device, {xv::drivers::AddressSpace::User, source.address,
                                 source.nonblocking},
                                count)
                : -1;
}

int
DeviceBackend::stat(xv::io::Metadata &value) {
  LockedInode guard(node_->owner(), *node_);
  if (node_->owner().status(node_, &value) < 0)
  {
    return -1;
  }
  return 0;
}

unsigned
DeviceBackend::poll(xv::sync::PollTable *table) {
  auto *device = session_;
  return device ? xv::routes::character_poll.send(*device, table) : POLLERR;
}

int
DeviceBackend::ioctl(unsigned request, xv::io::Buffer argument) {
  auto *device = session_;
  return device ? xv::routes::character_ioctl.send(*device, request, {xv::drivers::AddressSpace::User,
                                          argument.address, argument.nonblocking})
                : -1;
}

void
PipeBackend::close() {
  pipe_->close(writable_);
  this->~PipeBackend();
}

int
PipeBackend::read(xv::io::Buffer destination, int count) {
  return pipe_->read(destination.address, count, destination.nonblocking);
}

int
PipeBackend::write(xv::io::Buffer source, int count) {
  return pipe_->write(source.address, count, source.nonblocking);
}

unsigned
PipeBackend::poll(xv::sync::PollTable *table) {
  return pipe_->poll(writable_, table);
}

void
EndpointBackend::close() {
  xv::routes::character_close.send(*endpoint_);
  this->~EndpointBackend();
}

int
EndpointBackend::read(xv::io::Buffer destination, int count) {
  return xv::routes::character_read.send(*endpoint_,
      {xv::drivers::AddressSpace::User, destination.address, destination.nonblocking},
      count);
}

int
EndpointBackend::write(xv::io::Buffer source, int count) {
  return xv::routes::character_write.send(*endpoint_,
      {xv::drivers::AddressSpace::User, source.address, source.nonblocking}, count);
}

int
EndpointBackend::stat(xv::io::Metadata &value) {
  value = {};
  value.type = static_cast<short>(xv::io::MetadataKind::Device);
  value.nlink = 1;
  return 0;
}

unsigned
EndpointBackend::poll(xv::sync::PollTable *table) {
  return xv::routes::character_poll.send(*endpoint_, table);
}

int
EndpointBackend::ioctl(unsigned request, xv::io::Buffer argument) {
  return xv::routes::character_ioctl.send(*endpoint_, request, {xv::drivers::AddressSpace::User, argument.address,
                                    argument.nonblocking});
}
} // namespace xv::fs
