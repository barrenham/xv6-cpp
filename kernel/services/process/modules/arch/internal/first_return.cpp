module;
#include "kernel/core/support/param.h"
#include "kernel/io/plugins.h"
#include "kernel/core/support/flow.h"

module xv.process:arch.internal.first_return;
import :manager;
import :arch;
import :exec;
import :lifecycle;
import xv.kernel_services;
import xv.plugin_routes;

import xv.print;
import xv.memory_routes;
import xv.routes;
import xv.device_routes;

namespace xv::process
{

namespace flow = xv::flow;

struct Process::FirstReturnFlow
{
  struct Context
  {
    Process &owner;
    int &first;
  };

  static void
  unlock(Context &c) noexcept {
    c.owner.lock.release();
  }

  static bool
  first(Context &c) noexcept {
    return __atomic_load_n(&c.first, __ATOMIC_ACQUIRE);
  }

  static void
  initialize(Context &) noexcept {
    if (xv::routes::memory_boot_image.send().empty())
    {
      xv::print::panic("boot: missing userspace bootstrap (-initrd)");
    }
  }

  static void
  publish(Context &c) noexcept {
    __atomic_store_n(&c.first, 0, __ATOMIC_RELEASE);
  }

  static void
  execute_init(Context &c) noexcept {
    auto image = xv::routes::memory_boot_image.send();
    if (!image.empty())
    {
      xv::routes::boot_drivers.send();
      xv::routes::network_boot.send();
      xv::routes::start_network_timer.send();
      xv::routes::start_socket_collector.send();
      xv::routes::start_file_reclaimer.send();
      xv::routes::initialize_devices.send();
      xv::routes::start_device_monitor.send();
      // Bootstrap console descriptors require neither /dev nor a root directory.
      for (int descriptor = 0; descriptor < 3; ++descriptor)
      {
        auto *file = xv::routes::fs_file_allocate.send();
        if (!file)
        {
          xv::print::panic("boot console: no file slot");
        }
        xv::routes::fs_file_bind_endpoint.send(*file, xv::routes::console_device.send());
        if (xv::routes::fs_install_fd.send(c.owner.file_context(), file, 0, 0, nullptr) != descriptor)
        {
          xv::routes::fs_file_release.send(file);
          xv::print::panic("boot console: descriptor allocation");
        }
      }
      auto *disk = xv::routes::fs_create_boot_disk.send(0);
      if (!disk || xv::routes::fs_install_fd.send(c.owner.file_context(), disk, 0, 0, nullptr) != 3)
      {
        if (disk)
        {
          xv::routes::fs_file_release.send(disk);
        }
        xv::print::panic("boot disk: descriptor allocation");
      }
      auto storage = xv::routes::plugins_add.send("boot", "root-storage", 1, xv::plugins::Phase::BootArchive);
      auto available = xv::routes::plugins_begin.send(storage, nullptr, 0);
      if (!available || !xv::routes::plugins_complete.send(available, true))
      {
        xv::print::panic("boot: cannot publish root storage");
      }
      xv::routes::root_storage_available.send(storage);
      auto *resources = xv::routes::fs_create_fs_resources.send();
      if (!resources || xv::routes::fs_install_fd.send(c.owner.file_context(), resources, 0, 0, nullptr) != 4)
      {
        if (resources)
        {
          xv::routes::fs_file_release.send(resources);
        }
        xv::print::panic("boot resources: descriptor allocation");
      }
      char *arguments[] = {const_cast<char *>("/boot/fsboot"), nullptr};
      ExecutionStateManager::of(c.owner).trapframe->a0 = executable_loader().load_memory(
          c.owner, image.data, image.size, arguments[0], arguments,
          nullptr);
      return;
    }
  }

  static bool
  loaded(Context &c) noexcept {
    return ExecutionStateManager::of(c.owner).trapframe->a0 != -1;
  }

  static void
  fail(Context &) noexcept {
    xv::print::panic("exec");
  }

  static void
  user(Context &) noexcept {
    xv::routes::trap_return_to_user.send();
    __builtin_unreachable();
  }
  struct Unlock;
  struct Initialize;
  struct Publish;
  struct Execute;
  struct Fail;
  struct User;
  using Graph = flow::graph<
      Unlock,
      flow::types<flow::node<Unlock, flow::action<&unlock>,
                             flow::branch<flow::condition<&first>, flow::go<Initialize>,
                                          flow::go<User>>>,
                  flow::node<Initialize, flow::action<&initialize>, flow::go<Publish>>,
                  flow::node<Publish, flow::action<&publish>, flow::go<Execute>>,
                  flow::node<Execute, flow::action<&execute_init>,
                             flow::branch<flow::condition<&loaded>, flow::go<User>,
                                          flow::go<Fail>>>,
                  flow::node<Fail, flow::action<&fail>, flow::stop>,
                  flow::node<User, flow::action<&user>, flow::stop>>>;
};

// swtch enters here only on a process's first dispatch, holding its process lock.
void
first_return() {
  static int first = 1;
  Process::FirstReturnFlow::Context context{*current(), first};
  (void)Process::FirstReturnFlow::Graph::run<0>(context);
}

} // namespace xv::process
