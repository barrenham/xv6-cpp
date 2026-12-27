#pragma once
#include "kernel/io/sys_extensions.h"

namespace xv::sandbox_abi
{
inline constexpr unsigned Get = 0;
inline constexpr unsigned Restrict = 1;
inline constexpr unsigned long Base = 0;
inline constexpr unsigned SyscallLimit = xv::sysext::First + xv::sysext::Count;

struct Denials
{
  unsigned long words[(SyscallLimit + 63) / 64]{};

  constexpr bool contains(unsigned long number) const
  {
    return number < SyscallLimit && (words[number / 64] & (1UL << (number % 64)));
  }

  constexpr void add(unsigned number)
  {
    if (number < SyscallLimit)
      words[number / 64] |= 1UL << (number % 64);
  }
};

struct Info
{
  unsigned long id = Base;
  Denials denied;
};
}
