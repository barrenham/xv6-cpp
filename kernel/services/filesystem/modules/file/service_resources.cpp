module;
#include "kernel/io/driver_types.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/services/process/boundary/status.h"
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/fs_resources.h"
#include "kernel/io/volume.h"
#include "kernel/io/boot_assets.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
module xv.fs;
import xv.device_routes;
import xv.routes;
import xv.kernel_services;
import :file;
import :buffer;
import :platform;
import :vfs;

namespace xv::fs
{
namespace
{
using namespace xv::fsservice;

class ServiceResources final : public xv::io::IoObject, public xv::io::DeviceControl
{
public:

  ServiceResources() {
    lock_.init("fs resource capability");
  }

  int
  read(xv::io::Buffer, int) override {
    return -1;
  }

  int
  write(xv::io::Buffer, int) override {
    return -1;
  }

  unsigned
  poll(xv::sync::PollTable *) override {
    return POLLERR;
  }

  xv::io::Capability *
  capability(xv::io::CapabilityId id) override {
    return id == xv::io::DeviceControl::Id ? static_cast<xv::io::DeviceControl *>(this)
                                           : nullptr;
  }

  int
  ioctl(unsigned request, xv::io::Buffer address) override {
    if (request == xv::bootdata::OpenIoctl)
    {
      if (xv::routes::process_credentials_snapshot.send().effective_uid)
      {
        return -1;
      }
      auto *file = open_boot_asset(address.address);
      if (!file)
      {
        return -1;
      }
      int descriptor = install_fd(xv::routes::process_file_context.send(), file, 0, 0, nullptr);
      if (descriptor < 0)
      {
        files().release(file);
      }
      return descriptor;
    }
    if (request == StorageIoctl || request == NamedStorageIoctl || request == ManagerIoctl)
    {
      if (xv::routes::process_credentials_snapshot.send().effective_uid)
      {
        return -1;
      }
      if (request == StorageIoctl && address.address > 32767 / 16)
      {
        return -1;
      }
      File *file = nullptr;
      if (request == NamedStorageIoctl)
      {
        StorageName name;
        if (detail::copy_in(&name, true, address.address, sizeof(name)) < 0 ||
            name.text[sizeof(name.text) - 1])
          return -1;
        open_storage(name.text, file);
      }
      else
        file = request == StorageIoctl ? create_boot_disk(address.address) : create_mount_manager();
      if (!file)
      {
        return -1;
      }
      int fd = install_fd(xv::routes::process_file_context.send(), file, 0, 0, nullptr);
      if (fd < 0)
      {
        files().release(file);
      }
      return fd;
    }
    if (request == CloneIoctl)
    {
      auto *file = create_fs_resources();
      if (!file)
      {
        return -1;
      }
      int fd = install_fd(xv::routes::process_file_context.send(), file, 0, 0, nullptr);
      if (fd < 0)
      {
        files().release(file);
      }
      return fd;
    }
    if (request != QueryIoctl)
    {
      return -1;
    }
    return exchange(address.address, true);
  }

  int exchange(unsigned long address, bool user)
  {
    // Every query is serialized already. Keep its wire buffer in the owned
    // capability page, rather than retaining another large syscall stack frame.
    xv::sync::ScopedLock guard(lock_);
    auto &query = query_;
    if (detail::copy_in(&query, user, address, sizeof(query)) < 0 ||
        query.size != sizeof(query) || query.version != Version)
    {
      return -1;
    }
    detail::fill(query.data, 0, sizeof(query.data));
    query.result = -1;
    unsigned requested = query.count;
    query.count = 0;
    bool acquired = false;
    switch (query.operation)
    {
    case Operation::ProcessAfter:
      process(query);
      break;
    case Operation::ThreadAfter: {
      xv::process_abi::ThreadInfo source;
      if (query.index > 0x7fffffffU || query.pid < 0 ||
          !xv::routes::process_snapshot_thread_after.send(query.index, query.pid, source))
      {
        query.result = 0;
        break;
      }
      xv::fsservice::Thread record{};
      record.tid = source.tid;
      record.pid = source.pid;
      record.parent = source.parent;
      record.cpu_milliseconds = source.ticks / 10000;
      record.bytes = source.bytes;
      record.state = source.state;
      detail::move(record.name, source.name, sizeof(record.name));
      reply(query, record);
      break;
    }
    case Operation::Cpu:
      cpu(query);
      break;
    case Operation::System:
      system(query);
      break;
    case Operation::Mount:
      mount(query);
      break;
    case Operation::Provider:
      provider(query);
      break;
    case Operation::Filesystem:
      filesystem_type(query);
      break;
    case Operation::Cache:
      cache_statistics(query);
      break;
    case Operation::FileCache: {
      auto info = file_cache_info();
      xv::fsservice::FileCache record{info.pages, info.pending, info.idle_evictions,
                                      info.mapped_evictions, info.target};
      reply(query, record);
      break;
    }
    case Operation::KernelVersion: {
      const char *version = detail::kernel_version();
      unsigned count = 0;
      while (version[count] && count + 1 < PayloadSize)
      {
        ++count;
      }
      detail::move(query.data, version, count);
      query.count = count;
      query.result = 1;
      break;
    }
    case Operation::CaptureDescriptors:
      descriptors_ready_ = capture_descriptors(query);
      query.result = descriptors_ready_ ? 1 : -1;
      break;
    case Operation::Descriptor:
      descriptor(query);
      break;
    case Operation::CaptureExec:
      exec_.clear();
      exec_ready_ = xv::routes::process_inspect_exec.send(
          query.pid,
          query.index ? xv::process_abi::ExecField::Environment
                      : xv::process_abi::ExecField::CommandLine,
          exec_, query.inspector);
      query.offset = exec_.size();
      query.result = exec_ready_ ? 1 : -1;
      break;
    case Operation::ReadExec:
      if (exec_ready_ && requested <= PayloadSize && query.offset <= ~0U)
      {
        query.result =
            exec_.read(query.offset, false, reinterpret_cast<unsigned long>(query.data),
                       requested);
        query.count = query.result < 0 ? 0 : unsigned(query.result);
      }
      break;
    case Operation::EndExec:
      exec_.clear();
      exec_ready_ = false;
      query.result = 0;
      break;
    case Operation::Device:
      device(query, false);
      break;
    case Operation::DeviceByIndex:
      device(query, true);
      break;
    case Operation::Pty:
      pty(query);
      break;
    case Operation::RetainPty:
      if (query.index < xv::drivers::MaxNamedPtys)
      {
        // A held inode can outlive publication. Every new path lookup must
        // still prove that the master publishes this name at this instant.
        if (xv::routes::drivers_retain_named_pty.send(query.index))
        {
          acquired = !pinned_[query.index];
          if (pinned_[query.index])
          {
            xv::routes::drivers_release_named_pty.send(query.index);
          }
          else
          {
            pinned_[query.index] = true;
          }
          owner(query, query.index);
        }
      }
      break;
    case Operation::InspectPty:
      if (query.index < xv::drivers::MaxNamedPtys && pinned_[query.index])
      {
        owner(query, query.index);
      }
      break;
    case Operation::ReleasePty:
      if (query.index < xv::drivers::MaxNamedPtys && pinned_[query.index])
      {
        xv::routes::drivers_release_named_pty.send(query.index);
        pinned_[query.index] = false;
        query.result = 0;
      }
      break;
    default:
      return -1;
    }
    int result = detail::copy_out(user, address, &query, sizeof(query));
    if (acquired && (result < 0 || query.result < 0))
    {
      xv::routes::drivers_release_named_pty.send(query.index);
      pinned_[query.index] = false;
    }
    return result;
  }

  void
  close() override {
    // Service death releases pins even if it cannot deliver aggregate Forget.
    for (unsigned i = 0; i < xv::drivers::MaxNamedPtys; ++i)
    {
      if (pinned_[i])
      {
        xv::routes::drivers_release_named_pty.send(i);
      }
    }
    this->~ServiceResources();
    detail::free_page(this);
  }

private:

  template <class Record>
  static void
  reply(Query &query, const Record &record) {
    static_assert(sizeof(record) <= PayloadSize);
    detail::move(query.data, &record, sizeof(record));
    query.count = sizeof(record);
    query.result = 1;
  }

  static void
  process(Query &query) {
    detail::ProcessRecord source;
    if (query.index > 0x7fffffffU || !detail::process_after(query.index, source))
    {
      query.result = 0;
      return;
    }
    xv::fsservice::Process record;
    detail::fill(&record, 0, sizeof(record));
    record.pid = source.pid;
    record.parent = source.parent;
    record.group = source.group;
    record.session = source.session;
    record.uid = source.uid;
    record.effective_uid = source.effective_uid;
    record.gid = source.gid;
    record.effective_gid = source.effective_gid;
    record.bytes = source.bytes;
    record.state = source.state;
    detail::move(record.name, source.name, sizeof(record.name));
    reply(query, record);
  }

  static void
  cpu(Query &query) {
    detail::CpuRecord hardware;
    detail::CpuTime time;
    if (!detail::cpu_record(query.index, hardware) ||
        !detail::cpu_time(query.index, time))
    {
      query.result = 0;
      return;
    }
    xv::fsservice::Cpu record;
    detail::fill(&record, 0, sizeof(record));
    record.hart = hardware.hart;
    record.isa = hardware.isa;
    record.vendor = hardware.vendor;
    record.architecture = hardware.architecture;
    record.implementation = hardware.implementation;
    record.user = time.user;
    record.system = time.system;
    record.idle = time.idle;
    record.interrupts = time.interrupts;
    reply(query, record);
  }

  static void
  system(Query &query) {
    xv::fsservice::System record;
    detail::fill(&record, 0, sizeof(record));
    detail::memory_info(record.total_kib, record.free_kib);
    record.uptime = detail::uptime_ticks();
    record.boot_epoch = detail::boot_epoch_seconds();
    record.epoch = detail::epoch_seconds();
    auto counts = detail::system_counts();
    record.switches = counts.switches;
    record.processes = counts.processes;
    reply(query, record);
  }

  static void
  mount(Query &query) {
    // The request asks for one record. Avoid copying the complete mount table
    // onto a long-lived service's kernel stack for every item in an enumeration.
    MountSnapshot source;
    if (!filesystem().snapshot_mount(query.index, source))
    {
      query.result = 0;
      return;
    }
    xv::fsservice::Mount record;
    detail::fill(&record, 0, sizeof(record));
    detail::copy_fixed(record.path, source.path, sizeof(record.path));
    detail::copy_fixed(record.type, source.type, sizeof(record.type));
    record.readonly = source.readonly;
    record.nodev = source.nodev;
    reply(query, record);
  }

  static void
  provider(Query &query) {
    xv::userfs::ProviderInfo source;
    if (!userfs_provider(query.index, source))
    {
      query.result = 0;
      return;
    }
    xv::fsservice::Provider record;
    detail::fill(&record, 0, sizeof(record));
    detail::copy_fixed(record.type, source.type, sizeof(record.type));
    record.pid = source.pid;
    record.device = source.device;
    record.version = source.version;
    record.flags = source.flags;
    record.state = unsigned(source.state);
    reply(query, record);
  }

  static void
  filesystem_type(Query &query) {
    detail::FileSystemType source;
    if (!detail::registered_filesystem(query.index, source))
    {
      query.result = 0;
      return;
    }
    xv::fsservice::Filesystem record;
    detail::fill(&record, 0, sizeof(record));
    detail::copy_fixed(record.name, source.name, sizeof(record.name));
    record.nodev = source.nodev;
    reply(query, record);
  }

  static void
  cache_statistics(Query &query) {
    auto source = cache().statistics();
    xv::fsservice::Cache record;
    detail::fill(&record, 0, sizeof(record));
    detail::copy_fixed(record.name, cache().name(), sizeof(record.name));
#define FIELD(name) record.name = source.name
    FIELD(hits);
    FIELD(misses);
    FIELD(evictions);
    FIELD(lookup_steps);
    FIELD(reads);
    FIELD(writes);
    FIELD(eviction_steps);
    FIELD(locks);
    FIELD(contentions);
    FIELD(spins);
    FIELD(wait_ticks);
#undef FIELD
    record.tick_hz = 10000000;
    reply(query, record);
  }

  bool capture_descriptors(const Query &query)
  {
    using xv::fsservice::Descriptor;
    descriptors_.clear();
    int count = xv::routes::process_inspect_files.send(query.pid, nullptr, nullptr, query.inspector);
    while (count >= 0 && unsigned(count) <= __INT_MAX__ / sizeof(Descriptor))
    {
      if (!descriptors_.resize(unsigned(count) * sizeof(Descriptor)))
        break;
      struct Capture
      {
        PageBuffer &buffer;
        unsigned offset = 0;
        bool valid = true;
      } capture{descriptors_};
      auto collect = +[](void *context, unsigned fd, const FileInfo &file) {
        auto &c = *static_cast<Capture *>(context);
        if (c.offset == c.buffer.size())
          return;
        const Descriptor record{fd, file.flags, unsigned(file.kind), unsigned(file.type),
                                file.device, file.inode, file.identity, file.position};
        c.valid &= c.buffer.write(c.offset, false, reinterpret_cast<unsigned long>(&record),
                                  sizeof(record)) == sizeof(record);
        c.offset += sizeof(record);
      };
      const int used = xv::routes::process_inspect_files.send(query.pid, collect, &capture, query.inspector);
      if (used < 0 || !capture.valid)
        break;
      if (used <= count)
        return descriptors_.resize(unsigned(used) * sizeof(Descriptor));
      count = used;
    }
    descriptors_.clear();
    return false;
  }

  void descriptor(Query &query)
  {
    if (!descriptors_ready_)
      return;
    xv::fsservice::Descriptor record;
    if (query.index >= descriptors_.size() / sizeof(record))
    {
      query.result = 0;
      return;
    }
    if (descriptors_.read(query.index * sizeof(record), false,
                          reinterpret_cast<unsigned long>(&record), sizeof(record)) == sizeof(record))
      reply(query, record);
  }

  static void
  device(Query &query, bool by_identity) {
    query.result = 0;
    unsigned characters = 0;
    if (!by_identity || query.index < VolumeIndexBase)
    {
      for (unsigned i = 0; i < devices().count(); ++i)
      {
        const auto &entry = devices().entry(i);
        const auto name = xv::routes::characters_view.send(entry.name, 0);
        if (!name.size)
          continue;
        const auto index = characters++;
        if (index != query.index)
          continue;
        Device result{};
        result.index = index;
        result.major = entry.major;
        result.minor = entry.minor;
        result.mode = entry.mode;
        result.readonly = !(entry.mode & 0222);
        detail::copy_fixed(result.name, name.data, sizeof(result.name));
        reply(query, result);
        return;
      }
    }
    if (by_identity && query.index < VolumeIndexBase)
      return;
    const auto index = query.index - (by_identity ? VolumeIndexBase : characters);
    xv::volume::Info volume;
    if (!xv::routes::volume_enumerate.send(index, volume))
      return;
    Device result{};
    result.index = VolumeIndexBase + index;
    result.major = volume.major;
    result.minor = volume.minor;
    result.mode = 0440;
    result.block = result.readonly = 1;
    result.bytes = volume.sectors * xv::volume::SectorSize;
    detail::copy_fixed(result.name, volume.name, sizeof(result.name));
    reply(query, result);
  }

  static void
  owner(Query &query, unsigned number) {
    Pty result{};
    result.number = number;
    if (!xv::routes::drivers_named_pty_owner.send(number, result.uid, result.gid))
    {
      return;
    }
    detail::move(query.data, &result, sizeof(result));
    query.count = sizeof(result);
    query.result = 1;
  }

  static void
  pty(Query &query) {
    unsigned numbers[xv::drivers::MaxNamedPtys];
    unsigned count = xv::routes::drivers_named_pty_ids.send(numbers, xv::drivers::MaxNamedPtys);
    if (query.index >= count)
    {
      query.result = 0;
      return;
    }
    owner(query, numbers[query.index]);
  }

  Query query_;
  PageBuffer exec_;
  PageBuffer descriptors_;
  bool exec_ready_ = false, descriptors_ready_ = false;
  xv::sync::SleepLock lock_;
  bool pinned_[xv::drivers::MaxNamedPtys]{};
};
} // namespace

File *
create_fs_resources() {
  auto *file = files().allocate();
  if (!file)
  {
    return nullptr;
  }
  auto *page = detail::allocate_page();
  if (!page)
  {
    files().release(file);
    return nullptr;
  }
  static_assert(sizeof(ServiceResources) <= 4096);
  auto *resources = new (page) ServiceResources;
  files().bind_object(*file, *resources);
  return file;
}

int query_resident_resources(File &file, xv::fsservice::Query &query)
{
  auto *resources = static_cast<ServiceResources *>(files().object(&file));
  return resources->exchange(reinterpret_cast<unsigned long>(&query), false);
}
} // namespace xv::fs
