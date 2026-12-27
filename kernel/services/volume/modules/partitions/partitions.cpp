#include "kernel/io/volume.h"
#include "kernel/services/volume/shared/partition_probe.h"

namespace xv::volume
{
namespace
{
enum class Table { None, Mbr, Gpt };
unsigned long little(const unsigned char *bytes, unsigned size)
{
  unsigned long result = 0;
  for (unsigned i = 0; i < size; ++i)
    result |= static_cast<unsigned long>(bytes[i]) << (i * 8);
  return result;
}

unsigned crc32(unsigned crc, const unsigned char *bytes, unsigned size)
{
  for (unsigned i = 0; i < size; ++i)
  {
    crc ^= bytes[i];
    for (unsigned bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320U & (0U - (crc & 1)));
  }
  return crc;
}

bool mbr_signature(const unsigned char *sector)
{
  return sector[510] == 0x55 && sector[511] == 0xaa;
}

struct MbrEntry
{
  unsigned type;
  unsigned long first;
  unsigned long sectors;

  bool extended() const { return type == 0x05 || type == 0x0f || type == 0x85; }

  bool within(unsigned long limit) const
  {
    return first && sectors && first < limit && sectors <= limit - first;
  }
};

MbrEntry mbr_entry(const unsigned char *sector, unsigned index)
{
  const auto *entry = sector + 446 + 16 * index;
  return {entry[4], little(entry + 8, 4), little(entry + 12, 4)};
}

bool read_logical(PartitionProbe &probe, MbrEntry container)
{
  const auto end = container.first + container.sectors;
  auto ebr = container.first;
  unsigned number = 5;
  for (;;)
  {
    if (!probe.reserve(probe.context, ebr))
      return false;
    probe.read(probe.context, ebr, probe.buffer);
    if (!mbr_signature(probe.buffer))
      return false;
    const auto logical = mbr_entry(probe.buffer, 0);
    const auto link = mbr_entry(probe.buffer, 1);
    if (mbr_entry(probe.buffer, 2).type || mbr_entry(probe.buffer, 3).type)
      return false;
    if (logical.type &&
        (logical.type == 0xee || logical.extended() || !logical.within(end - ebr) ||
         !probe.add(probe.context, number++, ebr + logical.first, logical.sectors)))
      return false;
    if (!link.type)
      return true;
    if (!link.extended() || !link.within(container.sectors))
      return false;
    ebr = container.first + link.first;
  }
}
} // namespace

static Table identify(const unsigned char *sector)
{
  if (!mbr_signature(sector))
    return Table::None;
  for (unsigned i = 0; i < 4; ++i)
    if (mbr_entry(sector, i).type == 0xee)
      return Table::Gpt;
  for (unsigned i = 0; i < 4; ++i)
    if (mbr_entry(sector, i).type)
      return Table::Mbr;
  return Table::None;
}

static bool read_mbr(PartitionProbe &probe)
{
  MbrEntry entries[4];
  unsigned extended = 0;
  for (unsigned i = 0; i < 4; ++i)
  {
    entries[i] = mbr_entry(probe.buffer, i);
    const auto &entry = entries[i];
    if (!entry.type)
      continue;
    if (!entry.within(probe.sectors))
      return false;
    for (unsigned j = 0; j < i; ++j)
    {
      const auto &other = entries[j];
      if (other.type && entry.first < other.first + other.sectors &&
          other.first < entry.first + entry.sectors)
        return false;
    }
    if (entry.extended())
    {
      if (extended)
        return false;
      extended = i + 1;
    }
    else if (!probe.add(probe.context, i + 1, entry.first, entry.sectors))
      return false;
  }
  return !extended || read_logical(probe, entries[extended - 1]);
}

static bool read_gpt(PartitionProbe &probe, bool backup)
{
  if (probe.sectors < 4)
    return false;
  const auto last = probe.sectors - 1;
  const auto header = backup ? last : 1UL;
  auto *bytes = probe.buffer;
  probe.read(probe.context, header, bytes);
  constexpr unsigned long Signature = 0x5452415020494645UL; // EFI PART
  auto header_size = little(bytes + 12, 4);
  if (little(bytes, 8) != Signature || little(bytes + 8, 4) != 0x00010000 ||
      header_size < 92 || header_size > SectorSize || little(bytes + 20, 4) ||
      little(bytes + 24, 8) != header || little(bytes + 32, 8) != (backup ? 1 : last))
    return false;
  const auto header_crc = little(bytes + 16, 4);
  for (unsigned i = 16; i < 20; ++i)
    bytes[i] = 0;
  if (~crc32(~0U, bytes, header_size) != header_crc)
    return false;

  const auto first_usable = little(bytes + 40, 8);
  const auto last_usable = little(bytes + 48, 8);
  const auto table = little(bytes + 72, 8);
  const auto entries = little(bytes + 80, 4);
  const auto entry_size = little(bytes + 84, 4);
  const auto table_crc = little(bytes + 88, 4);
  if (first_usable <= 1 || first_usable > last_usable || last_usable >= last ||
      !entries || entries > 32768 || entry_size < 128 || entry_size > 4096 || (entry_size & (entry_size - 1)) ||
      table <= 1 || table >= last)
    return false;
  auto remaining = entries * entry_size;
  const auto table_sectors = (remaining - 1) / SectorSize + 1;
  if (table_sectors > last - table ||
      (backup ? table <= last_usable : table + table_sectors > first_usable))
    return false;

  unsigned crc = ~0U;
  unsigned long offset = 0;
  for (auto sector = table; remaining; ++sector)
  {
    probe.read(probe.context, sector, bytes);
    const unsigned size = remaining < SectorSize ? remaining : SectorSize;
    crc = crc32(crc, bytes, size);
    for (unsigned at = 0; at < size; at += 128)
    {
      if ((offset + at) % entry_size || (!little(bytes + at, 8) && !little(bytes + at + 8, 8)))
        continue;
      const auto first = little(bytes + at + 32, 8);
      const auto end = little(bytes + at + 40, 8);
      if (first < first_usable || end < first || end > last_usable ||
          !probe.add(probe.context, (offset + at) / entry_size + 1, first, end - first + 1))
        return false;
    }
    remaining -= size;
    offset += size;
  }
  return ~crc == table_crc;
}
bool scan_partitions(PartitionProbe &probe)
{
  probe.read(probe.context, 0, probe.buffer);
  const auto table = identify(probe.buffer);
  if (table == Table::Gpt && !read_gpt(probe, false))
  {
    probe.reset(probe.context);
    if (!read_gpt(probe, true))
      probe.reset(probe.context);
  }
  if (table == Table::Mbr && !read_mbr(probe))
    probe.reset(probe.context);
  return table != Table::None;
}
} // namespace xv::volume
