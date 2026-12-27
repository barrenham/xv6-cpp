module;
#include "kernel/io/driver_types.h"
#include "kernel/core/support/placement_new.hpp"
#include "kernel/io/posix_errno.h"
#include "kernel/io/volume.h"
#include "kernel/services/volume/modules/partitions/partitions.h"

module xv.volume;
import xv.device_routes;
import xv.routes;
import :internal_routes;
import xv.memory_routes;
import xv.runtime;
import xv.sync;

namespace xv::volume
{
namespace
{
using xv::drivers::BlockDevice;
using xv::drivers::BlockOperation;
using xv::routes::block_transfer;

struct Record
{
  Info info;
  BlockDevice *device = nullptr;
  unsigned long first = 0;
  unsigned lease = 0;
  bool writable = true;
  Record *next = nullptr;
};

struct Disk
{
  Record whole;
  Disk *next = nullptr;
};

constinit xv::sync::SpinLock registry;
constinit Disk *disks = nullptr, *tail = nullptr;
constinit unsigned next_id = 1, next_lease = 1, next_minor = 0;
constexpr unsigned PartitionMajor = 259;
constexpr unsigned MinorCount = 32768;

bool equal(const char *a, const char *b)
{
  return xv::runtime::compare_text(a, b, sizeof(Info::name)) == 0;
}

bool overlap(const Record &left, const Record &right)
{
  return left.first < right.first + right.info.sectors &&
         right.first < left.first + left.info.sectors;
}

bool partition_name(char (&name)[14], const char *disk, unsigned number)
{
  unsigned prefix = 0;
  while (disk[prefix])
  {
    name[prefix] = disk[prefix];
    ++prefix;
  }
  char digits[10];
  unsigned count = 0;
  for (; number; number /= 10)
    digits[count++] = '0' + number % 10;
  const bool separator = name[prefix - 1] >= '0' && name[prefix - 1] <= '9';
  if (prefix + separator + count >= sizeof(name))
    return false;
  if (separator)
    name[prefix++] = 'p';
  while (count)
    name[prefix++] = digits[--count];
  return true;
}

template <class T>
T *allocate()
{
  auto *memory = xv::routes::memory_allocate_object.send(sizeof(T), alignof(T));
  return memory ? new (memory) T{} : nullptr;
}

void clear(Record *&list)
{
  while (auto *record = list)
  {
    list = record->next;
    xv::routes::memory_free_object.send(record);
  }
}

struct Scan
{
  Disk &disk;
  Record *last;
  Record *reserved = nullptr;
  unsigned count = 0, reserved_count = 0;

  static void read(void *context, unsigned long sector, void *data)
  {
    auto &scan = *static_cast<Scan *>(context);
    block_transfer.send(*scan.disk.whole.device, BlockOperation::Read, sector, data, SectorSize);
  }

  static bool add(void *context, unsigned number, unsigned long first, unsigned long sectors)
  {
    auto &scan = *static_cast<Scan *>(context);
    return scan.record(number, first, sectors);
  }

  static bool reserve(void *context, unsigned long sector)
  {
    auto &scan = *static_cast<Scan *>(context);
    return scan.record(0, sector, 1);
  }

  bool record(unsigned number, unsigned long first, unsigned long sectors)
  {
    if (number ? count == MinorCount : reserved_count == MinorCount)
      return false;
    Record candidate;
    candidate.first = first;
    candidate.info.sectors = sectors;
    for (auto *part = disk.whole.next; part; part = part->next)
      if (overlap(candidate, *part))
        return false;
    for (auto *metadata = reserved; metadata; metadata = metadata->next)
      if (overlap(candidate, *metadata))
        return false;
    if (number && !partition_name(candidate.info.name, disk.whole.info.name, number))
      return false;
    auto *entry = allocate<Record>();
    if (!entry)
      return false;
    *entry = candidate;
    if (number)
    {
      entry->device = disk.whole.device;
      entry->info.major = PartitionMajor;
      last->next = entry;
      last = entry;
      ++count;
    }
    else
    {
      entry->next = reserved;
      reserved = entry;
      ++reserved_count;
    }
    return true;
  }

  void reset()
  {
    clear(disk.whole.next);
    clear(reserved);
    last = &disk.whole;
    count = reserved_count = 0;
  }
};

template <class Predicate>
Record *find(Predicate predicate)
{
  for (auto *disk = disks; disk; disk = disk->next)
    for (auto *record = &disk->whole; record; record = record->next)
      if (predicate(*record))
        return record;
  return nullptr;
}

Record *lookup(unsigned id, bool leased)
{
  if (!id)
    return nullptr;
  xv::sync::ScopedLock guard(registry);
  return find([&](const Record &record) {
    return (leased ? record.lease : record.info.id) == id;
  });
}

bool perform(const Record &record, bool writing, unsigned long sector, void *data, unsigned bytes)
{
  if (!data || !bytes || bytes % SectorSize || sector >= record.info.sectors ||
      bytes / SectorSize > record.info.sectors - sector || (writing && !record.writable))
    return false;
  block_transfer.send(*record.device, writing ? BlockOperation::Write : BlockOperation::Read,
                      record.first + sector, data, bytes);
  return true;
}
} // namespace

void wire_routes()
{
  using namespace xv::routes;
  volume_initialize.bind(initialize);
  xv::routes::publish_disk.bind(xv::volume::publish_disk);
  volume_enumerate.bind(enumerate);
  volume_lookup_device.bind(lookup_device);
  volume_acquire.bind(acquire);
  volume_release.bind(release);
  volume_transfer.bind(transfer);
  volume_read_raw.bind(read_raw);
  volume_flush.bind([](unsigned lease) { return flush(lease, true); });
  volume_flush_raw.bind([](unsigned id) { return flush(id, false); });
}

void initialize()
{
  registry.init("volume registry");
  internal::scan.bind(scan_partitions);
}

bool publish_disk(const char *name, unsigned major, unsigned minor, BlockDevice &device)
{
  unsigned length = 0;
  for (; length < sizeof(Info::name) && name[length]; ++length)
    if (name[length] == '/')
      return false;
  if (!length || length == sizeof(Info::name) || major > 32767 || minor > 32767 ||
      major == PartitionMajor || equal(name, ".") || equal(name, "..") || equal(name, "pts"))
    return false;

  const auto sectors = xv::routes::block_capacity.send(device);
  if (!sectors || sectors > (~0UL >> 1) / SectorSize)
    return false;
  auto *disk = allocate<Disk>();
  auto *buffer = static_cast<unsigned char *>(xv::routes::memory_allocate_page.send(0));
  if (!disk || !buffer)
  {
    if (buffer) xv::routes::memory_free_page.send(buffer, 0);
    if (disk) xv::routes::memory_free_object.send(disk);
    return false;
  }
  auto &whole = disk->whole;
  xv::runtime::copy_fixed(whole.info.name, name, sizeof(whole.info.name));
  whole.info.major = major;
  whole.info.minor = minor;
  whole.info.sectors = sectors;
  whole.device = &device;

  Scan scan{*disk, &whole};
  PartitionProbe probe{&scan, Scan::read, Scan::add, Scan::reserve,
                       [](void *context) { static_cast<Scan *>(context)->reset(); },
                       sectors, buffer};
  whole.writable = !internal::scan.send(probe);
  clear(scan.reserved);
  xv::routes::memory_free_page.send(buffer, 0);

  {
    xv::sync::ScopedLock guard(registry);
    bool duplicate = find([&](const Record &record) {
      return (record.info.major == major && record.info.minor == minor) ||
             (record.device == &device);
    }) != nullptr;
    for (auto *record = &whole; record && !duplicate; record = record->next)
      duplicate = find([&](const Record &existing) {
        return equal(record->info.name, existing.info.name);
      }) != nullptr;
    if (!duplicate && scan.count <= MinorCount - next_minor)
    {
      for (auto *record = &whole; record; record = record->next)
      {
        record->info.id = next_id++;
        if (record != &whole)
          record->info.minor = next_minor++;
      }
      if (tail)
        tail->next = disk;
      else
        disks = disk;
      tail = disk;
      return true;
    }
  }
  clear(whole.next);
  xv::routes::memory_free_object.send(disk);
  return false;
}

bool enumerate(unsigned index, Info &result)
{
  xv::sync::ScopedLock guard(registry);
  auto *record = find([&](const Record &) { return index-- == 0; });
  if (!record)
    return false;
  result = record->info;
  return true;
}

bool lookup_device(unsigned major, unsigned minor, Info &result)
{
  xv::sync::ScopedLock guard(registry);
  auto *record = find([&](const Record &item) {
    return item.info.major == major && item.info.minor == minor;
  });
  if (!record)
    return false;
  result = record->info;
  return true;
}

int acquire(const char *source, Lease &result)
{
  result = {};
  if (equal(source, "0"))
    source = "vda";
  else if (equal(source, "1"))
    source = "vdb";
  else if (xv::runtime::compare_text(source, "/dev/", 5) == 0)
    source += 5;

  xv::sync::ScopedLock guard(registry);
  auto *record = find([&](const Record &item) { return equal(item.info.name, source); });
  if (!record)
    return -ENOENT;
  if (find([&](const Record &item) {
    return item.lease && item.device == record->device && overlap(item, *record);
  }))
    return -EBUSY;
  if (!next_lease)
    return -ENOSPC;
  record->lease = next_lease++;
  result = {record->lease, record->info.sectors, record->writable};
  return 0;
}

void release(unsigned lease)
{
  if (!lease)
    return;
  xv::sync::ScopedLock guard(registry);
  if (auto *record = find([&](const Record &item) { return item.lease == lease; }))
    record->lease = 0;
}

bool transfer(unsigned lease, bool writing, unsigned long sector, void *data, unsigned bytes)
{
  auto *record = lookup(lease, true);
  // The caller retains the lease for the duration of its synchronous request.
  return record && perform(*record, writing, sector, data, bytes);
}

bool read_raw(unsigned volume, unsigned long sector, void *data, unsigned bytes)
{
  auto *record = lookup(volume, false);
  return record && perform(*record, false, sector, data, bytes);
}

bool flush(unsigned id, bool leased)
{
  auto *record = lookup(id, leased);
  if (!record)
    return false;
  xv::routes::block_flush.send(*record->device);
  return true;
}
} // namespace xv::volume
