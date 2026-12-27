module;
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "kernel/io/plugins.h"
module xv.fs;
import :userfs;
import :platform;
import :vfs;

namespace xv::fs
{
namespace
{
constinit xv::sync::SpinLock registry_lock;
UserFileSystem *providers[xv::userfs::ProviderCapacity]{};
unsigned next_device = 0x10000;
xv::plugins::Handle root_storage = 0;
bool root_mounted = false;

bool is_root(const char *path) { return path[0] == '/' && !path[1]; }

bool
valid(const xv::userfs::Registration &r) {
  if (r.size != sizeof(r) || r.version != xv::userfs::Version ||
      (r.flags & ~(xv::userfs::ReadOnly | xv::userfs::Snapshots)) || !r.max_payload ||
      ((r.flags & xv::userfs::Snapshots) &&
       (!(r.flags & xv::userfs::ReadOnly) ||
        (r.operations & xv::userfs::SnapshotOperations) !=
            xv::userfs::SnapshotOperations)) ||
      r.max_payload > xv::userfs::DataSize || r.root.node != 1 ||
      r.root.type != T_DIR || !r.root.links || r.root.links > 32767 ||
      r.root.mode > 07777 || (r.operations & ~xv::userfs::AllOperations) ||
      (r.operations & xv::userfs::ReadOperations) != xv::userfs::ReadOperations)
  {
    return false;
  }
  if (r.type[0] < 'a' || r.type[0] > 'z' || r.type[31])
  {
    return false;
  }
  for (unsigned i = 0; r.type[i]; ++i)
  {
    char c = r.type[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'))
    {
      return false;
    }
  }
  return true;
}

bool
activate_mount(const char *path, UserFileSystem &provider) {
  bool result = filesystem().mount_service(path, provider);
  provider.attached(result);
  if (result && is_root(path))
  {
    xv::sync::ScopedLock guard(registry_lock);
    root_mounted = true;
  }
  return result;
}

void
collect() {
  UserFileSystem *dead[xv::userfs::ProviderCapacity]{};
  unsigned count = 0;
  registry_lock.acquire();
  for (auto &provider : providers)
  {
    if (provider && provider->retired())
    {
      dead[count++] = provider;
      provider = nullptr;
    }
  }
  registry_lock.release();
  for (unsigned i = 0; i < count; ++i)
  {
    dead[i]->destroy();
  }
}

File *
create(const xv::userfs::Registration &registration, bool anonymous) {
  collect();
  auto *file = files().allocate();
  if (!file)
  {
    return nullptr;
  }
  unsigned device = __atomic_fetch_add(&next_device, 1U, __ATOMIC_RELAXED);
  registry_lock.acquire();
  auto phase = root_storage && !root_mounted ? xv::plugins::Phase::BootArchive
                                             : xv::plugins::Phase::Runtime;
  registry_lock.release();
  auto *fs = UserFileSystem::create(device, registration, anonymous, phase);
  if (!fs)
  {
    files().release(file);
    return nullptr;
  }
  bool inserted = false;
  registry_lock.acquire();
  for (auto &entry : providers)
  {
    if (!entry)
    {
      entry = fs;
      inserted = true;
      break;
    }
  }
  registry_lock.release();
  if (!inserted)
  {
    fs->destroy();
    files().release(file);
    return nullptr;
  }
  files().bind_object(*file, fs->endpoint());
  return file;
}
} // namespace

void
initialize_userfs_plugins() {
  registry_lock.init("filesystem plugins");
}

void
set_userfs_root_storage(xv::plugins::Handle storage) {
  xv::sync::ScopedLock guard(registry_lock);
  root_storage = storage;
}

File *
create_userfs() {
  xv::userfs::Registration registration;
  detail::copy_fixed(registration.type, "userfs", sizeof(registration.type));
  return create(registration, true);
}

File *
register_userfs(const xv::userfs::Registration &registration) {
  return valid(registration) ? create(registration, false) : nullptr;
}

bool
mount_userfs(File &file, const char *path) {
  UserFileSystem *selected = nullptr;
  registry_lock.acquire();
  for (auto *fs : providers)
  {
    if (fs && files().object(&file) == &fs->endpoint() &&
        fs->claim_mount(is_root(path) ? root_storage : 0))
    {
      selected = fs;
      break;
    }
  }
  registry_lock.release();
  if (!selected)
  {
    return false;
  }
  return activate_mount(path, *selected);
}

int
mount_registered_userfs(const char *type, const char *path) {
  UserFileSystem *selected = nullptr;
  registry_lock.acquire();
  for (auto *fs : providers)
  {
    if (fs && !fs->anonymous() && !detail::compare(type, fs->name(), 32) &&
        fs->claim_mount(is_root(path) ? root_storage : 0))
    {
      selected = fs;
      break;
    }
  }
  registry_lock.release();
  if (!selected)
  {
    return -1;
  }
  return activate_mount(path, *selected) ? 0 : -1;
}

int
mount_resident_backend(const char *path, const xv::userfs::Registration &registration,
                       ResidentBackend backend) {
  collect();
  const auto device = __atomic_fetch_add(&next_device, 1U, __ATOMIC_RELAXED);
  registry_lock.acquire();
  const auto requirement = is_root(path) ? root_storage : 0;
  const auto phase = root_storage && !root_mounted ? xv::plugins::Phase::BootArchive
                                                 : xv::plugins::Phase::Runtime;
  registry_lock.release();
  auto *fs = valid(registration) ? UserFileSystem::create(device, registration, false, phase)
                                : nullptr;
  if (!fs)
  {
    backend.destroy(backend.instance);
    return -1;
  }
  fs->bind_resident(backend);
  if (!fs->claim_mount(requirement))
  {
    fs->destroy();
    return -1;
  }
  registry_lock.acquire();
  for (auto &entry : providers)
  {
    if (!entry)
    {
      entry = fs;
      registry_lock.release();
      const bool mounted = activate_mount(path, *fs);
      if (!mounted) collect();
      return mounted ? 0 : -1;
    }
  }
  registry_lock.release();
  fs->attached(false);
  fs->destroy();
  return -1;
}

bool
userfs_provider(unsigned index, xv::userfs::ProviderInfo &info) {
  xv::sync::ScopedLock guard(registry_lock);
  for (auto *fs : providers)
  {
    if (fs && fs->describe_provider(info) && !index--)
    {
      return true;
    }
  }
  return false;
}

bool
userfs_type(unsigned index, char *name) {
  xv::sync::ScopedLock guard(registry_lock);
  for (unsigned i = 0; i < xv::userfs::ProviderCapacity; ++i)
  {
    auto *fs = providers[i];
    xv::userfs::ProviderInfo info;
    if (!fs || fs->anonymous() || !fs->describe_provider(info) ||
        info.state == xv::userfs::ProviderState::Stopped)
    {
      continue;
    }
    bool duplicate = false;
    for (unsigned j = 0; j < i; ++j)
    {
      xv::userfs::ProviderInfo other;
      if (providers[j] && !providers[j]->anonymous() &&
          providers[j]->describe_provider(other) &&
          other.state != xv::userfs::ProviderState::Stopped &&
          !detail::compare(other.type, info.type, 32))
      {
        duplicate = true;
      }
    }
    if (!duplicate && !index--)
    {
      detail::copy_fixed(name, info.type, 32);
      return true;
    }
  }
  return false;
}
} // namespace xv::fs

namespace xv::fs
{
bool can_reclaim_file_objects()
{
  if (detail::filesystem_service_context() || detail::virtual_memory_context())
  {
    return false;
  }
  if (filesystem().namespace_held()) { return false; }
  xv::sync::ScopedLock guard(registry_lock);
  for (auto *provider : providers)
  {
    if (provider && (provider->operation_held() ||
                     provider->provider_pid() == detail::current_pid())) { return false; }
  }
  return true;
}
}
