module;
#include "kernel/io/characters.h"
#include "kernel/io/driver_types.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/internet_socket.h"
#include "kernel/core/support/types.h"
#include "kernel/core/support/param.h"
#include "kernel/io/legacy_dirent.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/mman.h"
#include "kernel/io/volume.h"
#include "kernel/io/fs_control.h"
#include "kernel/core/support/placement_new.hpp"

module xv.fs;
import xv.device_routes;
import xv.routes;
import xv.object_routes;
import xv.socket_routes;
import :file_flow;
import :platform;
import :operations;
import :pipe;

namespace xv::fs
{
extern "C++"
{
bool
File::nonblocking() const {
  return __atomic_load_n(&status_flags_, __ATOMIC_ACQUIRE) & O_NONBLOCK;
}
}


int
OpenFileTable::fcntl(File *file, int command, unsigned flags) {
  if (command == F_GETFL)
  {
    return __atomic_load_n(&file->status_flags_, __ATOMIC_ACQUIRE);
  }
  if (command != F_SETFL || (flags & ~(O_ACCMODE | O_NONBLOCK | O_APPEND)))
  {
    return -1;
  }
  auto old = __atomic_load_n(&file->status_flags_, __ATOMIC_ACQUIRE);
  for (;;)
  {
    unsigned value = (old & O_ACCMODE) | (flags & (O_NONBLOCK | O_APPEND));
    if (__atomic_compare_exchange_n(&file->status_flags_, &old, value, false,
                                    __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
    {
      return 0;
    }
  }
}

void
OpenFileTable::initialize() {
  lock_.init("open files");
}

struct OpenFilePage
{
  static constexpr unsigned PageBytes = 4096;
  OpenFilePage *previous = nullptr, *next = nullptr;
  unsigned live = 0;
  File entries[(PageBytes - 32) / sizeof(File)]{};
};
static_assert(sizeof(OpenFilePage) <= OpenFilePage::PageBytes);

File *
OpenFileTable::allocate_locked() {
  if (!next_identity_)
    return nullptr;

  for (auto *page = pages_; page; page = page->next)
  {
    for (auto &file : page->entries)
    {
      if (file.ref)
        continue;
      ++page->live;
      file.ref = 1;
      file.page_ = page;
      file.message_refs_ = 0;
      file.backend_ = nullptr;
      file.network_socket_ = nullptr;
      __atomic_store_n(&file.ready_, false, __ATOMIC_RELAXED);
      file.identity_ = {};
      file.identity_.identity = next_identity_++;
      return &file;
    }
  }
  return nullptr;
}

File *
OpenFileTable::allocate() {
  {
    xv::sync::ScopedLock guard(lock_);
    auto *file = allocate_locked();
    if (file || !next_identity_)
      return file;
  }

  // Allocation can enter reclaim. Recheck the table after dropping its lock.
  auto *storage = detail::allocate_page();
  lock_.acquire();
  auto *file = allocate_locked();
  if (!file && storage && next_identity_)
  {
    auto *page = new (storage) OpenFilePage;
    page->next = pages_;
    if (pages_)
      pages_->previous = page;
    pages_ = page;
    file = allocate_locked();
    storage = nullptr;
  }
  lock_.release();
  if (storage)
    detail::free_page(storage);
  return file;
}

void
OpenFileTable::recycle(File &file) {
  lock_.acquire();
  auto *page = file.page_;
  file.backend_ = nullptr;
  file.network_socket_ = nullptr;
  file.ref = 0;
  if (--page->live)
  {
    lock_.release();
    return;
  }
  auto **head = page->previous ? &page->previous->next : &pages_;
  *head = page->next;
  if (page->next)
    page->next->previous = page->previous;
  lock_.release();
  page->~OpenFilePage();
  detail::free_page(page);
}

File *
OpenFileTable::retain(File *file) {
  xv::sync::ScopedLock guard(lock_);
  if (file->ref < 1)
  {
    detail::fail("file: retain dead reference");
  }
  ++file->ref;
  return file;
}

void
OpenFileTable::release(File *file) {
  lock_.acquire();
  if (file->ref > 1)
  {
    --file->ref;
    const bool only_messages = file->ref == int(file->message_refs_);
    lock_.release();
    if (only_messages)
      xv::routes::fs_last_external_file_ref.publish();
    return;
  }
  ReleaseFlow::Context context{*this, *file};
  (void)ReleaseFlow::Graph::run<0>(context);
}

void
OpenFileTable::configure(File &file, xv::io::IoObject &object, bool readable,
                         bool writable, bool nonblocking, FileKind kind,
                         const Inode *node) {
  file.identity_.kind = kind;
  if (node)
  {
    file.identity_.type = node->kind();
    file.identity_.device = node->device();
    file.identity_.inode = node->number();
  }
  else
  {
    file.identity_.type = kind == FileKind::Socket     ? T_SOCKET
                          : kind == FileKind::Terminal ? T_DEVICE
                                                       : 0;
  }
  file.backend_ = &object;
  file.readable = readable;
  file.writable = writable;
  unsigned mode = readable ? (writable ? O_RDWR : O_RDONLY) : O_WRONLY;
  __atomic_store_n(&file.status_flags_, mode | (nonblocking ? O_NONBLOCK : 0),
                   __ATOMIC_RELEASE);
  __atomic_store_n(&file.ready_, true, __ATOMIC_RELEASE);
}

bool
OpenFileTable::bind_inode(File &file, Inode &node, bool readable, bool writable,
                          bool nonblocking, bool append) {
  BindInodeFlow::Context context{*this,    file,        node,  readable,
                                 writable, nonblocking, append};
  (void)BindInodeFlow::Graph::run<0>(context);
  return context.result;
}

void
OpenFileTable::bind_endpoint(File &file, xv::drivers::CharacterDevice &endpoint) {
  static_assert(sizeof(EndpointBackend) <= File::BackendBytes &&
                alignof(EndpointBackend) <= 16);
  auto *backend = new (file.backend_storage_) EndpointBackend(endpoint);
  configure(file, *backend, true, true, false, FileKind::Terminal);
}

void
OpenFileTable::bind_object(File &file, xv::io::IoObject &object, bool nonblocking,
                           bool readable, bool writable) {
  configure(file, object, readable, writable, nonblocking,
            object.capability(xv::io::CapabilityId::LocalSocket)
                ? FileKind::Socket
                : FileKind::Unknown);
}

namespace
{
class IpcFileBackend final : public xv::io::IoObject
{
public:
  explicit IpcFileBackend(xv::io::IoObject &endpoint) : endpoint_(endpoint) {}

  int filesystem_control(unsigned long address, unsigned access) override
  {
    return xv::routes::io_object_filesystem_control.send(endpoint_, address, access);
  }

  int read(xv::io::Buffer destination, int count) override
  {
    return xv::routes::io_object_read.send(endpoint_, destination, count);
  }

  int write(xv::io::Buffer source, int count) override
  {
    return xv::routes::io_object_write.send(endpoint_, source, count);
  }

  unsigned poll(xv::sync::PollTable *table) override
  {
    return xv::routes::io_object_poll.send(endpoint_, table);
  }

  int getdents64(xv::io::Buffer destination, int count) override
  {
    return xv::routes::io_object_getdents64.send(endpoint_, destination, count);
  }

  long seek(long offset, int origin) override
  {
    return xv::routes::io_object_seek.send(endpoint_, offset, origin);
  }

  unsigned long position() const override
  {
    return xv::routes::io_object_position.send(endpoint_);
  }

  int resize(unsigned size) override { return xv::routes::io_object_resize.send(endpoint_, size); }
  int sync() override { return xv::routes::io_object_sync.send(endpoint_); }
  int stat(xv::io::Metadata &value) override { return xv::routes::io_object_stat.send(endpoint_, value); }

  xv::io::Capability *capability(xv::io::CapabilityId id) override
  {
    return xv::routes::io_object_capability.send(endpoint_, id);
  }

  void close() override
  {
    xv::routes::io_object_close.send(endpoint_);
    this->~IpcFileBackend();
  }

private:
  xv::io::IoObject &endpoint_;
};

class NetworkSocketBackend final : public xv::io::IoObject
{
public:
  explicit NetworkSocketBackend(xv::io::InternetSocket &socket) : socket_(socket) {}

  int read(xv::io::Buffer buffer, int count) override
  {
    return xv::routes::net_socket_read.send(socket_, buffer, count);
  }

  int write(xv::io::Buffer buffer, int count) override
  {
    return xv::routes::net_socket_write.send(socket_, buffer, count);
  }

  unsigned poll(xv::sync::PollTable *table) override
  {
    return xv::routes::net_socket_poll.send(socket_, table);
  }

  int stat(xv::io::Metadata &metadata) override
  {
    return xv::routes::net_socket_stat.send(socket_, metadata);
  }

  void close() override
  {
    xv::routes::net_socket_close.send(socket_);
  }

private:
  xv::io::InternetSocket &socket_;
};
}

void OpenFileTable::bind_ipc_object(File &file, xv::io::IoObject &endpoint,
                                   bool nonblocking, bool readable, bool writable)
{
  static_assert(sizeof(IpcFileBackend) <= File::BackendBytes && alignof(IpcFileBackend) <= 16);
  auto *backend = new (file.backend_storage_) IpcFileBackend(endpoint);
  bind_object(file, *backend, nonblocking, readable, writable);
}

void
OpenFileTable::bind_network_socket(File &file, xv::io::InternetSocket &socket, bool nonblocking) {
  static_assert(sizeof(NetworkSocketBackend) <= File::BackendBytes &&
                alignof(NetworkSocketBackend) <= 16);
  auto *backend = new (file.backend_storage_) NetworkSocketBackend(socket);
  file.network_socket_ = &socket;
  configure(file, *backend, true, true, nonblocking, FileKind::Socket);
}

xv::io::InternetSocket *
OpenFileTable::network_socket(File *file) const {
  return file ? file->network_socket_ : nullptr;
}

xv::io::IoObject *
OpenFileTable::object(File *file) const {
  return file ? file->backend_ : nullptr;
}

bool
OpenFileTable::describe(File *file, FileInfo &result) const {
  if (!file || !__atomic_load_n(&file->ready_, __ATOMIC_ACQUIRE))
  {
    return false;
  }
  result = file->identity_;
  result.flags = __atomic_load_n(&file->status_flags_, __ATOMIC_ACQUIRE);
  result.position = file->backend_->position();
  return true;
}

void
OpenFileTable::bind_pipe(File &file, Pipe &pipe, bool writable) {
  static_assert(sizeof(PipeBackend) <= File::BackendBytes &&
                alignof(PipeBackend) <= 16);
  auto *backend = new (file.backend_storage_) PipeBackend(pipe, writable);
  configure(file, *backend, !writable, writable, false, FileKind::Pipe);
}

int
OpenFileTable::read(File *file, unsigned long address, int count) {
  if (!file || !file->readable || !file->backend_)
  {
    return -EBADF;
  }
  if (count < 0)
  {
    return -EINVAL;
  }
  return file->backend_->read({address, file->nonblocking()}, count);
}

int
OpenFileTable::write(File *file, unsigned long address, int count) {
  if (!file || !file->writable || !file->backend_)
  {
    return -EBADF;
  }
  if (count < 0)
  {
    return -EINVAL;
  }
  return file->backend_->write(
      {address, file->nonblocking(),
       bool(__atomic_load_n(&file->status_flags_, __ATOMIC_ACQUIRE) & O_APPEND)},
      count);
}

int
OpenFileTable::stat(File *file, unsigned long address) {
  xv::io::Metadata value{};
  if (!file->backend_ || file->backend_->stat(value) < 0)
  {
    return -1;
  }
  return detail::copy_out(true, address, &value, sizeof(value));
}

int
OpenFileTable::ioctl(File *file, unsigned request, unsigned long argument) {
  if (request == xv::fscontrol::Ioctl)
  {
    if (!file->backend_)
    {
      return -1;
    }
    unsigned access = (file->readable ? xv::fscontrol::Readable : 0) |
                      (file->writable ? xv::fscontrol::Writable : 0);
    return file->backend_->filesystem_control(argument, access);
  }
  return xv::routes::io_object_device_control.send(file->backend_, request,
                                                  {argument, file->nonblocking()});
}

unsigned
OpenFileTable::poll(File *file, xv::sync::PollTable *table) {
  unsigned events = file->backend_ ? file->backend_->poll(table) : POLLNVAL;
  if (!file->readable)
  {
    events &= ~POLLIN;
  }
  if (!file->writable)
  {
    events &= ~POLLOUT;
  }
  return events;
}

xv::drivers::CharacterDevice *
open_registered_device(Inode *node, bool nonblocking) {
  auto *device = devices().get(node->device_major(), node->device_minor());
  return device ? xv::routes::character_open.send(*device, nonblocking) : nullptr;
}

bool
open_registered_block(Inode *node, bool writable, xv::volume::Info &info) {
  return !writable && node->device_major() >= 0 && node->device_minor() >= 0 &&
         xv::routes::volume_lookup_device.send(node->device_major(), node->device_minor(), info);
}

void
DeviceRegistry::attach(unsigned major, xv::drivers::CharacterDevice &device) {
  attach("", major, 0, device);
}

void
DeviceRegistry::attach(const char *name, unsigned major, unsigned minor,
                       xv::drivers::CharacterDevice &device, unsigned mode) {
  AttachFlow::Context context{*this, name, major, minor, &device, mode};
  (void)AttachFlow::Graph::run<0>(context);
}

const DeviceRegistry::Entry &
DeviceRegistry::entry(unsigned index) const {
  const auto *page = &first_page_;
  for (; index >= EntryPage::Capacity; index -= EntryPage::Capacity)
    page = page->next;
  return page->entries[index];
}

DeviceRegistry::Entry *
DeviceRegistry::append_slot(unsigned index) {
  const unsigned slot = index % EntryPage::Capacity;
  if (index && !slot)
  {
    static_assert(sizeof(EntryPage) <= 4096);
    auto *page = detail::allocate_page();
    if (!page)
      return nullptr;
    last_page_->next = new (page) EntryPage;
    last_page_ = last_page_->next;
  }
  return &last_page_->entries[slot];
}

xv::drivers::CharacterDevice *
DeviceRegistry::get(int major, int minor) const {
  if (major < 0 || minor < 0)
  {
    return nullptr;
  }
  for (unsigned i = 0; i < count(); ++i)
  {
    if (entry(i).device && entry(i).major == static_cast<unsigned>(major) &&
        entry(i).minor == static_cast<unsigned>(minor))
    {
      return entry(i).device;
    }
  }
  return nullptr;
}

bool
DeviceRegistry::attach_dynamic_character(const char *name, unsigned major,
                                         unsigned minor, unsigned mode,
                                         xv::drivers::CharacterDevice &device) {
  // Runtime writers are serialized by the module manager. Existing entries
  // never move or disappear, so readers need only an acquire count snapshot.
  auto length = 0U;
  while (length < 14 && name[length])
  {
    if (name[length] == '/')
    {
      return false;
    }
    ++length;
  }
  auto index = count();
  if (!length || length >= 14 || major > 32767 || minor > 32767 ||
      (mode & ~0777U) || detail::compare(name, ".", 14) == 0 ||
      detail::compare(name, "..", 14) == 0 || detail::compare(name, "pts", 14) == 0)
  {
    return false;
  }
  for (unsigned i = 0; i < index; ++i)
  {
    if (detail::compare(xv::routes::characters_view.send(entry(i).name, 0).data, name, 14) == 0 ||
        (entry(i).device && entry(i).major == major &&
         entry(i).minor == minor))
    {
      return false;
    }
  }
  xv::characters::Handle label;
  if (xv::routes::characters_create.send(xv::characters::Encoding::Bytes, {name, length}, label)
      != xv::characters::Status::Ok)
    return false;
  auto *slot = append_slot(index);
  if (!slot)
  {
    xv::routes::characters_release.send(label);
    return false;
  }
  auto &record = *slot;
  record.name = label;
  record.major = major;
  record.minor = minor;
  record.device = &device;
  record.mode = mode;
  __atomic_store_n(&count_, index + 1, __ATOMIC_RELEASE);
  return true;
}

int
OpenFileTable::getdents64(File *file, unsigned long address, int count) {
  return file && file->readable && file->backend_
             ? file->backend_->getdents64({address, file->nonblocking()}, count)
             : -1;
}

long
OpenFileTable::seek(File *file, long offset, int origin) {
  return file && file->backend_ ? file->backend_->seek(offset, origin) : -1;
}

int
OpenFileTable::resize(File *file, unsigned size) {
  return file && file->writable && file->backend_ ? file->backend_->resize(size)
                                                  : -EBADF;
}

int
OpenFileTable::sync(File *file) {
  return file && file->backend_ ? file->backend_->sync() : -1;
}
} // namespace xv::fs

namespace xv::fs
{
File *
OpenFileTable::retain_message(File *file) {
  xv::sync::ScopedLock guard(lock_);
  if (file->ref < 1)
  {
    detail::fail("file: message retain dead reference");
  }
  ++file->ref;
  ++file->message_refs_;
  return file;
}

void
OpenFileTable::release_message(File *file) {
  {
    xv::sync::ScopedLock guard(lock_);
    if (!file->message_refs_)
    {
      detail::fail("file: unowned message reference");
    }
    --file->message_refs_;
  }
  release(file);
}

unsigned
OpenFileTable::external_references(File *file) {
  xv::sync::ScopedLock guard(lock_);
  return file && file->ref > 0 ? unsigned(file->ref) - file->message_refs_ : 0;
}

} // namespace xv::fs

namespace xv::fs
{
bool
OpenFileTable::exchange_nonblocking(File *file, bool value) {
  auto previous = value ? __atomic_fetch_or(&file->status_flags_, unsigned(O_NONBLOCK),
                                            __ATOMIC_ACQ_REL)
                        : __atomic_fetch_and(&file->status_flags_,
                                             ~unsigned(O_NONBLOCK), __ATOMIC_ACQ_REL);
  return previous & O_NONBLOCK;
}
} // namespace xv::fs

namespace xv::fs
{
int
OpenFileTable::map_file(File *file, unsigned long offset, unsigned pages, bool shared,
                        bool writing, FileMapping *&mapping,
                        unsigned &maximum_protection) {
  mapping = nullptr;
  if (!file || !file->backend_)
  {
    return -EBADF;
  }
  if (file->identity_.kind != FileKind::Node || file->identity_.type != T_FILE)
  {
    return -ENODEV;
  }
  if (!file->readable || (shared && writing && !file->writable))
  {
    return -EACCES;
  }
  auto *node = static_cast<InodeBackend *>(file->backend_)->node_;
  if (!node->owner().mappable())
  {
    return -ENODEV;
  }
  if (shared && writing && node->owner().read_only())
  {
    return -EACCES;
  }
  maximum_protection = PROT_READ | PROT_EXEC;
  if (!shared || (file->writable && !node->owner().read_only()))
  {
    maximum_protection |= PROT_WRITE;
  }
  int error = 0;
  mapping = FileMapping::create(node, offset, pages, error);
  if (!mapping)
  {
    return error;
  }
  if (shared && writing && (error = mapping->enable_write()) < 0)
  {
    mapping->release();
    mapping = nullptr;
    return error;
  }
  return 0;
}
} // namespace xv::fs
