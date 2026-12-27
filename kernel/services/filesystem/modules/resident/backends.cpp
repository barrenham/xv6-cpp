module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/posix_errno.h"
#include "kernel/io/fs_resources.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
#include "user/fs/backends/ext3/volume.h"

module xv.fs;
import :resident;
import :kpaths;
import xv.memory_routes;
import :platform;
import :file;
import xv.device_routes;
import xv.kernel_services;
import :userfs;
import xv.userfs.ramfs;
import xv.userfs.ext3;
import xv.userfs.ext4;
import xv.userfs.xv6;
import xv.userfs.devfs;
import xv.userfs.procfs;
import xv.userfs.resources;

namespace xv::fs
{
namespace
{
class KernelStorage final : public ::userfs::MemoryStorage
{
public:
  void *allocate(unsigned bytes) override
  {
    unsigned order = 0;
    while ((4096UL << order) < bytes + sizeof(Header)) ++order;
    const bool slab = bytes <= 2048 - sizeof(Header);
    auto *memory = slab ? xv::routes::memory_allocate_object.send(bytes + sizeof(Header), alignof(Header))
                        : xv::routes::memory_allocate_page.send(order);
    if (!memory) return nullptr;
    return new (memory) Header{order, slab} + 1;
  }

  void release(void *memory) override
  {
    if (!memory) return;
    auto *header = static_cast<Header *>(memory) - 1;
    if (header->slab)
      xv::routes::memory_free_object.send(header);
    else
      xv::routes::memory_free_page.send(header, header->order);
  }

private:
  struct alignas(16) Header { unsigned order; bool slab; };
};

constinit KernelStorage storage;

class Disk final : public xv::ext3::Io
{
public:
  explicit Disk(File &file) : file_(file)
  {
    xv::io::Metadata metadata{};
    if (files().object(&file_)->stat(metadata) == 0)
      size_ = metadata.size;
  }

  ~Disk() { files().release(&file_); }
  bool read(xv::ext3::u64 offset, void *data, unsigned count) override
  {
    return transfer_resident_disk(file_, offset, data, count, false) == int(count);
  }
  bool write(xv::ext3::u64 offset, const void *data, unsigned count) override
  {
    return transfer_resident_disk(file_, offset, const_cast<void *>(data), count, true) == int(count);
  }
  bool flush() override { return files().object(&file_)->sync() == 0; }
  xv::ext3::u64 size_bytes() const override { return size_; }
  xv::ext3::u32 now_seconds() const override { return xv::routes::drivers_realtime_seconds.send(); }
  void *allocate_page() override { return detail::allocate_page(); }
  void free_page(void *page) override { detail::free_page(page); }

private:
  File &file_;
  unsigned long size_ = 0;
};

template <class Backend>
struct DiskInstance
{
  explicit DiskInstance(File &file) : disk(file), backend(disk) {}
  Disk disk;
  Backend backend;
};

template <class Backend>
struct Instance
{
  template <class... Args>
  explicit Instance(Args &&... args) : backend(static_cast<Args &&>(args)...) {}
  Backend backend;
};

template <class Instance>
int publish(const char *type, const char *path, Instance &instance)
{
  auto &backend = instance.backend;
  xv::userfs::Registration registration;
  detail::copy_fixed(registration.type, type, sizeof(registration.type));
  registration.flags = backend.flags();
  registration.operations = backend.operations();
  registration.root = backend.root();
  return mount_resident_backend(path, registration, {&instance,
      [](void *object, xv::userfs::Message &message) {
        auto &backend = static_cast<Instance *>(object)->backend;
        ::userfs::dispatch_request(message, backend);
        if (backend.maintenance_pending())
          (void)backend.maintain();
      },
      [](void *object) {
        static_cast<Instance *>(object)->~Instance();
        storage.release(object);
      }, backend.cache_flags()});
}

template <class Backend>
int mount_disk(const char *type, const char *path, const char *disk)
{
  using Volume = DiskInstance<Backend>;
  File *file;
  const int result = open_storage(disk, file);
  if (result < 0) return result;
  auto *memory = storage.allocate(sizeof(Volume));
  if (!memory)
  {
    files().release(file);
    return -ENOMEM;
  }
  auto &instance = *new (memory) Volume(*file);
  if (!instance.backend.initialize())
  {
    instance.~Volume();
    storage.release(memory);
    return -EINVAL;
  }
  return publish(type, path, instance);
}

template <class Backend>
int mount_resource(const char *type, const char *path)
{
  using Provider = Instance<Backend>;
  auto *file = create_fs_resources();
  if (!file) return -ENOMEM;
  auto *memory = storage.allocate(sizeof(Provider));
  if (!memory)
  {
    files().release(file);
    return -ENOMEM;
  }
  ::userfs::Resources::Channel channel{reinterpret_cast<unsigned long>(file),
      [](unsigned long handle, xv::fsservice::Query &query) {
        return query_resident_resources(*reinterpret_cast<File *>(handle), query);
      },
      [](unsigned long handle) { files().release(reinterpret_cast<File *>(handle)); }};
  auto &instance = *new (memory) Provider(channel);
  return publish(type, path, instance);
}

bool is(const char *left, const char *right) { return !detail::compare(left, right, 32); }
}

void *allocate_backend_memory(unsigned bytes) { return storage.allocate(bytes); }
void release_backend_memory(void *memory) { storage.release(memory); }

int mount_builtin_backend(const char *type, const char *path,
                          const char *source, const char *options)
{
  const bool has_source = source && *source;
  const bool has_options = options && *options;
  if (is(type, "ramfs"))
  {
    if (has_source) return -EINVAL;
    unsigned mode = 0755;
    if (has_options && !is(options, "workers=1") && !is(options, "workers=2"))
    {
      if (detail::compare(options, "mode=", 5)) return -EINVAL;
      mode = 0;
      for (const char *digit = options + 5; digit < options + 9; ++digit)
      {
        if (*digit < '0' || *digit > '7') return -EINVAL;
        mode = mode * 8 + *digit - '0';
      }
      if (options[9]) return -EINVAL;
    }
    using Provider = Instance<::userfs::MemoryBackend>;
    auto *memory = storage.allocate(sizeof(Provider));
    if (!memory) return -ENOMEM;
    auto &instance = *new (memory) Provider(storage, mode);
    if (!instance.backend.ready())
    {
      instance.~Provider();
      storage.release(memory);
      return -ENOMEM;
    }
    return publish(type, path, instance);
  }
  if (is(type, "kpaths"))
  {
    if (has_source || has_options)
      return -EINVAL;
    using Provider = Instance<RouteFilesystem>;
    auto *memory = storage.allocate(sizeof(Provider));
    if (!memory)
      return -ENOMEM;
    auto &instance = *new (memory) Provider;
    if (!instance.backend.initialize())
    {
      instance.~Provider();
      storage.release(memory);
      return -ENOMEM;
    }
    return publish(type, path, instance);
  }
  if (is(type, "devfs"))
    return has_source || has_options ? -EINVAL : mount_resource<::userfs::DeviceBackend>(type, path);
  if (is(type, "proc") || is(type, "procfs"))
    return has_source || has_options ? -EINVAL : mount_resource<::userfs::ProcessBackend>("proc", path);

  const bool root = is(path, "/");
  if (!is(type, "ext3") && !is(type, "xv6") && !is(type, "ext4") && !(root && is(type, "auto")))
    return -ENODEV;
  if (has_options)
    return -EINVAL;
  const char *disk = has_source ? source : root ? "vda" : "vdb";
  if (is(type, "ext3"))
    return mount_disk<::userfs::Ext3Backend>(type, path, disk);
  if (is(type, "xv6"))
    return mount_disk<::userfs::Xv6Backend>(type, path, disk);
  if (is(type, "ext4"))
    return mount_disk<::userfs::Ext4Backend>(type, path, disk);

  int result = mount_disk<::userfs::Ext3Backend>("ext3", path, disk);
  return result == -EINVAL ? mount_disk<::userfs::Xv6Backend>("xv6", path, disk) : result;
}
}

extern "C" void *malloc(unsigned bytes) { return xv::fs::allocate_backend_memory(bytes); }
extern "C" void free(void *memory) { xv::fs::release_backend_memory(memory); }

extern "C" char *strcpy(char *out, const char *in)
{
  char *start = out;
  while ((*out++ = *in++)) {}
  return start;
}

extern "C" unsigned strlen(const char *text)
{
  unsigned size = 0;
  while (text[size]) ++size;
  return size;
}

extern "C" int strcmp(const char *left, const char *right)
{
  while (*left && *left == *right) { ++left; ++right; }
  return static_cast<unsigned char>(*left) - static_cast<unsigned char>(*right);
}
