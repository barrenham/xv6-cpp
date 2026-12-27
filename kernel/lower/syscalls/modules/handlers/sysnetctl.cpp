module;
#include "kernel/io/address_space_handle.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/services/network/boundary/abi/netctl.h"
#include "kernel/services/network/boundary/abi/errno.h"
#include "kernel/services/network/boundary/abi/firewall.h"
#include "kernel/core/support/flow.h"
export module xv.syscall.network;
import xv.memory_routes;
import xv.kernel_services;
import xv.syscall.arguments;
import xv.routes;
namespace xv::syscall
{
namespace
{
namespace flow = xv::flow;
struct FirewallControlFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    int operation;
    unsigned long address;
    firewall_request &request;
    int result = -1;
  };
  static bool permitted(Context &c) noexcept
  {
    return (c.operation == FW_CHAIN || c.operation == FW_RULE) ||
           xv::routes::process_credentials_snapshot.from_lower().effective_uid == 0;
  }
  static bool copy_request(Context &c) noexcept
  {
    return xv::routes::vm_copy_in.from_lower(c.memory, &c.request, c.address, sizeof(c.request)) >= 0;
  }
  static void execute(Context &c) noexcept
  {
    c.result = xv::routes::firewall_control.from_lower(c.operation, c.request);
  }
  static bool has_output(Context &c) noexcept { return c.result > 0; }
  static bool copy_result(Context &c) noexcept
  {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.address, &c.request, sizeof(c.request)) >= 0;
  }
  static void bad_copy(Context &c) noexcept { c.result = -EFAULT; }
  struct Permission;
  struct CopyRequest;
  struct Execute;
  struct CopyResult;
  struct BadCopy;
  using Graph = flow::graph<
      Permission,
      flow::types<flow::node<Permission, flow::noop,
                             flow::branch<flow::condition<&permitted>,
                                          flow::go<CopyRequest>, flow::stop>>,
                  flow::node<CopyRequest, flow::noop,
                             flow::branch<flow::condition<&copy_request>,
                                          flow::go<Execute>, flow::go<BadCopy>>>,
                  flow::node<Execute, flow::action<&execute>,
                             flow::branch<flow::condition<&has_output>,
                                          flow::go<CopyResult>, flow::stop>>,
                  flow::node<CopyResult, flow::noop,
                             flow::branch<flow::condition<&copy_result>, flow::stop,
                                          flow::go<BadCopy>>>,
                  flow::node<BadCopy, flow::action<&bad_copy>, flow::stop>>>;
};
struct NetworkControlFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    int operation;
    unsigned long address;
    netctl_request &request;
    int result = -1;
  };
  static bool permitted(Context &c) noexcept
  {
    return (c.operation == NETCTL_LINK || c.operation == NETCTL_ADDRESS ||
            c.operation == NETCTL_ROUTE || c.operation == NETCTL_NEIGHBOR ||
            c.operation == NETCTL_BRIDGE_PORT || c.operation == NETCTL_BRIDGE_FDB ||
            c.operation == NETCTL_DHCP_STATUS) ||
           xv::routes::process_credentials_snapshot.from_lower().effective_uid == 0;
  }
  static bool copy_request(Context &c) noexcept
  {
    return xv::routes::vm_copy_in.from_lower(c.memory, &c.request, c.address, sizeof(c.request)) >= 0;
  }
  static void execute(Context &c) noexcept
  {
    c.result = xv::routes::network_control.from_lower(c.operation, c.request);
  }
  static bool has_output(Context &c) noexcept { return c.result > 0; }
  static bool copy_result(Context &c) noexcept
  {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.address, &c.request, sizeof(c.request)) >= 0;
  }
  static void bad_copy(Context &c) noexcept { c.result = -EFAULT; }
  struct CopyRequest;
  struct Permission;
  struct Execute;
  struct CopyResult;
  struct BadCopy;
  using Graph = flow::graph<
      CopyRequest,
      flow::types<flow::node<CopyRequest, flow::noop,
                             flow::branch<flow::condition<&copy_request>,
                                          flow::go<Permission>, flow::go<BadCopy>>>,
                  flow::node<Permission, flow::noop,
                             flow::branch<flow::condition<&permitted>,
                                          flow::go<Execute>, flow::stop>>,
                  flow::node<Execute, flow::action<&execute>,
                             flow::branch<flow::condition<&has_output>,
                                          flow::go<CopyResult>, flow::stop>>,
                  flow::node<CopyResult, flow::noop,
                             flow::branch<flow::condition<&copy_result>, flow::stop,
                                          flow::go<BadCopy>>>,
                  flow::node<BadCopy, flow::action<&bad_copy>, flow::stop>>>;
};

} // namespace

unsigned long sys_netctl()
{
  int operation;
  unsigned long address;
  argument_integer(0, &operation);
  argument_address(1, &address);
  auto &memory = xv::routes::process_memory_from_lower();
  if (operation >= FW_CHAIN && operation <= FW_ZERO)
  {
    firewall_request request;
    FirewallControlFlow::Context context{memory, operation, address, request};
    (void)FirewallControlFlow::Graph::run<0>(context);
    return context.result;
  }
  netctl_request request;
  NetworkControlFlow::Context context{memory, operation, address, request};
  (void)NetworkControlFlow::Graph::run<0>(context);
  return context.result;
}

XV_BOOT_SYSCALL(netctl)
} // namespace xv::syscall
