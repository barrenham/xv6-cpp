#pragma once

namespace xv::drivers
{
class CharacterDevice;
class BlockDevice;

inline constexpr unsigned MaxNamedPtys = 64;

enum class AddressSpace
{
  Kernel,
  User
};

struct IoBuffer
{
  AddressSpace space;
  unsigned long address;
  bool nonblocking = false;
};

enum class BlockOperation
{
  Read,
  Write
};

}
