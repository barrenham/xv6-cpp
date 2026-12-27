#pragma once

namespace xv::memory
{
struct PageTableStatistics
{
  unsigned long table_pages = 0;
  unsigned long leaves_4k = 0, leaves_2m = 0, leaves_1g = 0;
};

// The underlying boot pages remain reserved for the life of the kernel.
struct BootImage
{
  const void *data = nullptr;
  unsigned long size = 0;
  bool empty() const { return size == 0; }
};
}
