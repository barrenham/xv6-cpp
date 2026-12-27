#pragma once

namespace xv::volume
{
struct PartitionProbe
{
  void *context;
  void (*read)(void *, unsigned long sector, void *data);
  bool (*add)(void *, unsigned number, unsigned long first, unsigned long sectors);
  bool (*reserve)(void *, unsigned long sector);
  void (*reset)(void *);
  unsigned long sectors;
  unsigned char *buffer;
};

bool scan_partitions(PartitionProbe &);
} // namespace xv::volume
