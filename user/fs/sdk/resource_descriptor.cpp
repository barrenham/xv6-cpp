module;
#include "kernel/io/fs_resources.h"
#include "user/runtime/user.h"
module xv.userfs.resources;

namespace userfs
{
Resources::Channel Resources::from_descriptor(int descriptor)
{
  int fd = ioctl(descriptor, xv::fsservice::CloneIoctl, 0);
  if (fd < 0) return {};
  return {static_cast<unsigned long>(fd),
      [](unsigned long handle, xv::fsservice::Query &request) {
        return ioctl(handle, xv::fsservice::QueryIoctl, reinterpret_cast<unsigned long>(&request));
      },
      [](unsigned long handle) { close(handle); }};
}
}
