#pragma once

namespace xv::routes
{
enum class KernelWork
{
  NetworkTimers,
  SocketCollection,
  FileReclaim,
  DeviceHotplug,
};
}
