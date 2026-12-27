#pragma once

namespace xv::volume
{
inline constexpr unsigned SectorSize = 512;

struct Info
{
  unsigned id = 0;
  unsigned major = 0;
  unsigned minor = 0;
  unsigned long sectors = 0;
  char name[14]{};
};

struct Lease
{
  unsigned id = 0;
  unsigned long sectors = 0;
  bool writable = false;
};
} // namespace xv::volume
