#pragma once
#include "kernel/io/syscall_policy.h"
#include "kernel/lower/syscalls/boundary/syscall.h"

namespace xv::syscall
{
using Handler = unsigned long (*)();
inline constexpr unsigned BootPluginVersion = 1;

struct BootPlugin
{
  Handler handler;
  const char *name;
  unsigned number;
  unsigned version;
  unsigned flags = 0;
  bool (*initialize)() = nullptr;
};
}

// The linker collects these records from independently compiled syscall modules.
#define XV_BOOT_SYSCALL(name, ...)                                             \
  namespace                                                                   \
  {                                                                           \
  [[gnu::used, gnu::section(".xv.syscall_plugins"), gnu::aligned(8)]]            \
  constinit const ::xv::syscall::BootPlugin name##_plugin{                      \
      sys_##name, #name, SYS_##name, ::xv::syscall::BootPluginVersion           \
      __VA_OPT__(,) __VA_ARGS__};                                             \
  }
