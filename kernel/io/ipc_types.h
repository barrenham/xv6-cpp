#pragma once

namespace xv::ipc
{
class LocalSocket;
class SharedMemory;
class MessageQueue;

inline constexpr unsigned MaxRights = 4;
inline constexpr unsigned MaxVectors = 16;
inline constexpr unsigned MaxPacket = 3072;
// Bounded kernel RPCs finish before delivering a pending client signal.
inline constexpr unsigned KernelWait = 1U << 31;

struct Rights
{
  void *files[MaxRights]{};
  unsigned count = 0;
};

}
