module;
#include "kernel/core/support/flow.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/sys_extensions.h"
#include "kernel/services/process/boundary/execution.h"
#include "kernel/services/sandbox/boundary/operation.h"

#include "kernel/core/support/types.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"

module xv.syscall;
import xv.kernel_services;
import xv.routes;
import xv.lower_messages;

import xv.syscall.registry;
import xv.print;

namespace xv::syscall
{
namespace
{
namespace flow = xv::flow;
struct DispatchFlow
{
  struct Context
  {
    unsigned long argument;
    unsigned long number;
    Binding binding;
    unsigned long result = 0;
  };
  static bool known(Context &c) noexcept { return c.binding.handler != nullptr; }
  static void invoke(Context &c) noexcept
  {
    xv::routes::process_task_begin_system_call.from_lower();
    c.result = static_cast<unsigned long>(
        xv::routes::process_task_finish_system_call.from_lower(c.binding.flags, c.argument, c.binding.handler()));
    xv::routes::ipc_collect_deferred_socket_cycles.from_lower();
  }

  static bool
  restart(Context &c) noexcept {
    return (c.result == ~0UL || static_cast<long>(c.result) == -EINTR) &&
           (c.binding.flags & RestartOnStop) &&
           xv::routes::process_task_stop_requested.from_lower();
  }

  static void
  rewind(Context &c) noexcept {
    xv::routes::process_restart_syscall.from_lower(c.argument);
  }
  static void publish(Context &c) noexcept { xv::routes::process_syscall_result.from_lower(c.result); }
  static void unknown(Context &c) noexcept
  {
    if (c.number - xv::sysext::First < xv::sysext::Count)
    {
      xv::routes::process_syscall_result.from_lower(-ENOSYS);
      return;
    }
    xv::print::printk("%d %s: unknown sys call %lu\n", xv::routes::process_task_id.from_lower(),
                      xv::routes::process_task_debug_name.from_lower(), c.number);
    xv::routes::process_syscall_result.from_lower(-1);
  }
  struct Known;
  struct Invoke;
  struct Rewind;
  struct Publish;
  struct Unknown;
  using Graph = flow::graph<
      Known, flow::types<flow::node<Known, flow::noop,
                                    flow::branch<flow::condition<&known>,
                                                 flow::go<Invoke>, flow::go<Unknown>>>,
                         flow::node<Invoke, flow::action<&invoke>,
                                    flow::branch<flow::condition<&restart>,
                                                 flow::go<Rewind>, flow::go<Publish>>>,
                         flow::node<Rewind, flow::action<&rewind>, flow::stop>,
                         flow::node<Publish, flow::action<&publish>, flow::stop>,
                         flow::node<Unknown, flow::action<&unknown>, flow::stop>>>;
};

} // namespace

void wire_service_routes()
{
  xv::lower_messages::system_call.bind(dispatch);
  xv::routes::syscall_initialize.bind(initialize);
}

void initialize()
{
  load_boot_plugins();
}

void dispatch()
{
  const auto arguments = xv::routes::process_syscall_arguments.from_lower();
  const int pid = xv::routes::process_task_id.from_lower();
  if (!xv::routes::sandbox_authorize.from_lower(pid, xv::sandbox_abi::Operation::SystemCall, arguments.number))
  {
    xv::routes::process_syscall_result.from_lower(-EPERM);
    return;
  }
  const auto number = arguments.number;
  const auto binding = number <= ~0U ? lookup(static_cast<unsigned>(number)) : Binding{};
  DispatchFlow::Context context{arguments.values[0], number, binding};
  (void)DispatchFlow::Graph::run<0>(context);
}
} // namespace xv::syscall
