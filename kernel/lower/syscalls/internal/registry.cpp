module;
#include "kernel/io/plugins.h"
#include "kernel/io/sys_extensions.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"

module xv.syscall.registry;
import xv.plugin_routes;
import xv.print;

extern "C"
{
extern const xv::syscall::BootPlugin xv_syscall_plugins_begin[];
extern const xv::syscall::BootPlugin xv_syscall_plugins_end[];
}

namespace xv::syscall
{
namespace
{
constinit const BootPlugin *builtins[xv::sysext::First]{};
constinit Handler extensions[xv::sysext::Count]{};

bool is_extension(unsigned number)
{
  return number - xv::sysext::First < xv::sysext::Count;
}
}

void load_boot_plugins()
{
  for (auto *record = xv_syscall_plugins_begin; record != xv_syscall_plugins_end; ++record)
  {
    if (!record->number || record->number >= xv::sysext::First ||
        !record->name || !record->handler || record->version != BootPluginVersion ||
        (record->flags & ~PluginFlagMask) || builtins[record->number])
      xv::print::panic("invalid or duplicate boot syscall plugin");

    auto plugin = xv::routes::plugins_add.local("syscall", record->name, record->version,
                                                xv::plugins::Phase::Builtin);
    auto activation = xv::routes::plugins_begin.local(plugin, nullptr, 0);
    if (!activation)
      xv::print::panic("cannot start boot syscall plugin activation");
    const bool initialized = !record->initialize || record->initialize();
    if (!xv::routes::plugins_complete.local(activation, initialized) || !initialized)
      xv::print::panic("cannot activate boot syscall plugin");
    builtins[record->number] = record;
  }
}

Binding lookup(unsigned number)
{
  if (number < xv::sysext::First)
  {
    const auto *record = builtins[number];
    return record ? Binding{record->handler, record->flags} : Binding{};
  }
  if (is_extension(number))
  {
    auto handler = __atomic_load_n(&extensions[number - xv::sysext::First], __ATOMIC_ACQUIRE);
    return {handler, 0};
  }
  return {};
}

bool publish_extension(unsigned number, Handler handler)
{
  Handler expected = nullptr;
  return is_extension(number) && handler &&
         __atomic_compare_exchange_n(&extensions[number - xv::sysext::First], &expected,
                                     handler, false, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}

void withdraw_extension(unsigned number)
{
  if (is_extension(number))
    __atomic_store_n(&extensions[number - xv::sysext::First], nullptr, __ATOMIC_RELEASE);
}
}
