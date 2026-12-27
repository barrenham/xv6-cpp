#pragma once

namespace xv::arch
{
struct CpuHardware
{
  unsigned hart=0;
  unsigned long isa=0,vendor=0,architecture=0,implementation=0;
};
}
