module;
#include "kernel/core/support/placement_new.hpp"
module xv.fs;
import xv.routes;
import xv.memory_routes;
import :cache_api;
import :vfs;
import :platform;
import xv.print;

namespace xv::fs
{
namespace
{
alignas(LruBlockCache) unsigned char cache_storage[sizeof(LruBlockCache)];
LruBlockCache *system_cache = nullptr;
constinit VirtualFileSystem system_filesystem;
constinit OpenFileTable system_files;
constinit DeviceRegistry system_devices;
} // namespace

bool
detail::registered_filesystem(unsigned index, detail::FileSystemType &record) {
  if (!index)
  {
    record = {"userfs", true};
    return true;
  }
  if (!userfs_type(index - 1, record.storage))
  {
    return false;
  }
  record.name = record.storage;
  record.nodev = true;
  return true;
}

BlockCache &
cache() {
  return *system_cache;
}

VirtualFileSystem &
filesystem() {
  return system_filesystem;
}

OpenFileTable &
files() {
  return system_files;
}

DeviceRegistry &
devices() {
  return system_devices;
}

void
initialize_cache() {
  system_cache = new (cache_storage) LruBlockCache;
  xv::routes::memory_enable_file_reclaim.send();
  initialize_userfs_plugins();
  initialize_mount_manager();
  system_cache->set_transfer([](void *, unsigned lease, bool writing, unsigned long sector,
                               void *data, unsigned bytes) {
    return xv::routes::volume_transfer.send(lease, writing, sector, data, bytes);
  });
  system_cache->initialize();
}

} // namespace xv::fs
