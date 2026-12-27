module;
#include "kernel/services/network/boundary/abi/netctl.h"
#include "kernel/core/support/flow.h"
#include "kernel/services/network/boundary/abi/firewall.h"
module xv.net;

import xv.routes;
import xv.device_routes;
import :filter;
import :udp;
import :registry;
import :tcp;
import :ethernet_interface;
import :loopback;
import :tunnel;
import :control;
import :platform;
import :internal_routes;

namespace xv::net
{
namespace
{
constinit InterfaceRegistry interface_registry;
constinit RoutingTable routes(interface_registry);
constinit Firewall firewall;
constinit Ipv4Layer ip(interface_registry, routes);
constinit LoopbackInterface loopback;
constinit EthernetInterface ethernet[] = {
    {2, "eth0"}, {3, "eth1"}, {4, "eth2"}, {5, "eth3"}};
constexpr auto ipv4 = Ipv4Services::connect(ip);
constinit IcmpProtocol icmp(ipv4);
constinit UdpProtocol udp(ipv4, icmp.unreachable_route());
constinit TcpProtocol tcp(ipv4);
constinit SocketRegistry sockets(ipv4, udp.send_route(), tcp.send_route(), icmp.echo_route());
constinit IpInIpProtocol tunnels;
constinit BridgeManager bridges(interface_registry, routes, ip);
constinit LeaseConfiguration lease_configuration(interface_registry, routes, loopback);
constinit DhcpManager dhcp(interface_registry, ipv4, lease_configuration);
constinit NetworkManager manager(interface_registry, routes, loopback, &bridges, &dhcp);

struct TimedService
{
  internal::Request<void(unsigned long)> tick;
  internal::Request<unsigned long()> next_deadline;

  template <class Service>
  static constexpr TimedService connect(Service &service)
  {
    return {decltype(tick)::to<&Service::tick>(service),
            decltype(next_deadline)::to<&Service::next_deadline>(service)};
  }
};

constinit const auto interface_timers = TimedService::connect(interface_registry);
constinit const auto ipv4_timers = TimedService::connect(ip);
constinit const auto dhcp_timers = TimedService::connect(dhcp);
constinit const auto socket_timers = TimedService::connect(sockets);

bool
configure_qemu_defaults() {
#if !XV_NET_BOOT_DHCP
  for (unsigned i = 0; i < xv::routes::ethernet_count.send(); ++i)
  {
    auto &interface = ethernet[i];
    unsigned address = 0x0a00020f + (i << 8);
    unsigned network = address & 0xffffff00;
    if (!interface.add_address({address, 24}) ||
        !routes.add(address, 32, loopback, 0, 0, address, interface.id(), address) ||
        !routes.add(network, 24, interface, 0, 0, 0, interface.id(), address) ||
        !routes.add(0, 0, interface, network | 2, i * 10))
    {
      return false;
    }
  }
#endif
  return true;
}

void
initialize_loopback() {
  loopback.add_address({0x7f000001, 8});
  loopback.set_up(true);
  loopback.attach(ip);
  if (!interface_registry.add(loopback) || !routes.add(0x7f000000, 8, loopback))
  {
    detail::fail("loopback setup");
  }
}

bool ethernet_initialized[4]{};

void
hotplug_ethernet(unsigned slot, bool present) {
  if (slot >= 4)
  {
    return;
  }
  detail::TimerChange changed;
  auto &interface = ethernet[slot];
  if (!present)
  {
    {
      ConfigurationGuard guard;
      interface.present(false);
      dhcp.forget(interface);
      routes.remove_interface(interface);
      interface.reset_configuration();
      interface_registry.withdraw(interface);
    }
    bridges.forget(interface);
    interface.invalidate();
    return;
  }
  {
    ConfigurationGuard guard;
    interface.present(true);
    if (!ethernet_initialized[slot])
    {
      interface.initialize(xv::routes::ethernet_device.send(slot));
      interface.attach(ip);
      ethernet_initialized[slot] = true;
    }
    else
    {
      interface.reconnect(xv::routes::ethernet_device.send(slot));
    }
    interface.configure_link(true);
    if (interface_registry.publish(interface) < 0)
    {
      interface.present(false);
      return;
    }
    xv::routes::ethernet_receiver.send(interface.receiver(), slot);
  }
#if XV_NET_BOOT_DHCP
  netctl_request request{};
  request.version = NETCTL_VERSION;
  request.size = sizeof(request);
  request.ifindex = interface.id();
  (void)dhcp.execute(NETCTL_DHCP_START, request);
#endif
}

void
initialize_ethernet_interfaces() {
  for (unsigned i = 0; i < xv::routes::ethernet_count.send(); ++i)
  {
    auto &interface = ethernet[i];
    xv::routes::ethernet_receiver.send(interface.receiver(), i);
    interface.initialize(xv::routes::ethernet_device.send(i));
    ethernet_initialized[i] = true;
    interface.set_up(true);
    interface.attach(ip);
    if (!interface_registry.add(interface))
    {
      detail::fail("interface registry full");
    }
  }
}

void
attach_protocols() {
  ip.attach(1, icmp);
  ip.attach(17, udp);
  ip.attach(6, tcp);
  ip.attach(4, tunnels);
  icmp.attach(sockets);
  udp.attach(sockets);
  tcp.attach(sockets);
}

void
start_default_dhcp() {
#if XV_NET_BOOT_DHCP
  for (unsigned i = 0; i < xv::routes::ethernet_count.send(); ++i)
  {
    netctl_request request{};
    request.version = NETCTL_VERSION;
    request.size = sizeof(request);
    request.ifindex = ethernet[i].id();
    if (dhcp.execute(NETCTL_DHCP_START, request) < 0)
    {
      detail::fail("DHCP startup");
    }
  }
#endif
}
namespace flow = xv::flow;

struct InitializationFlow
{
  struct Context
  {
    NetworkSetup *setup;
    bool configured = false;
  };

  static void
  services(Context &) noexcept {
    firewall.initialize();
    ip.attach_filter(firewall);
    sockets.initialize();
    ip.initialize();
    loopback.initialize();
    dhcp.initialize();
  }

  static void
  local_interface(Context &) noexcept {
    initialize_loopback();
  }

  static void
  ethernet_interfaces(Context &) noexcept {
    initialize_ethernet_interfaces();
  }

  static void
  bridge_interfaces(Context &) noexcept {
    bridges.initialize();
  }

  static void
  protocols(Context &) noexcept {
    attach_protocols();
  }

  static void
  configure(Context &c) noexcept {
    c.configured = c.setup ? c.setup->configure(interface_registry, routes, ip, tunnels)
                           : configure_qemu_defaults();
  }

  static bool
  configured(Context &c) noexcept {
    return c.configured;
  }

  static bool
  seal_interfaces(Context &) noexcept {
    return interface_registry.seal();
  }

  static void
  seal_routes(Context &) noexcept {
    routes.seal();
  }

  static bool
  default_setup(Context &c) noexcept {
    return !c.setup;
  }

  static void
  start_dhcp(Context &) noexcept {
    start_default_dhcp();
  }

  static void
  invalid(Context &) noexcept {
    detail::fail("invalid network setup");
  }
  struct Services;
  struct Loopback;
  struct Ethernet;
  struct Bridges;
  struct Protocols;
  struct Configure;
  struct SealInterfaces;
  struct SealRoutes;
  struct Dhcp;
  struct Invalid;
  using Graph = flow::graph<
      Services,
      flow::types<
          flow::node<Services, flow::action<&services>, flow::go<Loopback>>,
          flow::node<Loopback, flow::action<&local_interface>, flow::go<Ethernet>>,
          flow::node<Ethernet, flow::action<&ethernet_interfaces>, flow::go<Bridges>>,
          flow::node<Bridges, flow::action<&bridge_interfaces>, flow::go<Protocols>>,
          flow::node<Protocols, flow::action<&protocols>, flow::go<Configure>>,
          flow::node<Configure, flow::action<&configure>,
                     flow::branch<flow::condition<&configured>,
                                  flow::go<SealInterfaces>, flow::go<Invalid>>>,
          flow::node<SealInterfaces, flow::noop,
                     flow::branch<flow::condition<&seal_interfaces>,
                                  flow::go<SealRoutes>, flow::go<Invalid>>>,
          flow::node<SealRoutes, flow::action<&seal_routes>,
                     flow::branch<flow::condition<&default_setup>, flow::go<Dhcp>,
                                  flow::stop>>,
          flow::node<Dhcp, flow::action<&start_dhcp>, flow::stop>,
          flow::node<Invalid, flow::action<&invalid>, flow::stop>>>;
};

} // namespace

int
firewall_control(unsigned operation, firewall_request &request) {
  return firewall.execute(operation, request);
}

int
control(unsigned operation, netctl_request &request) {
  detail::TimerChange changed;
  return manager.execute(operation, request);
}

const InterfaceRegistry &
interfaces() {
  return interface_registry;
}

const RoutingTable &
routing_table() {
  return routes;
}

SocketRegistry &
socket_registry() {
  return sockets;
}

void
initialize(NetworkSetup *setup) {
  InitializationFlow::Context ctx{setup};
  (void)InitializationFlow::Graph::run<0>(ctx);
  xv::routes::network_device_changed.subscribe(hotplug_ethernet);
}

void
timer_tick() {
  const auto now = detail::milliseconds();
  interface_timers.tick.send(now);
  ipv4_timers.tick.send(now);
  dhcp_timers.tick.send(now);
  socket_timers.tick.send(now);
  // Protocol timers can enqueue packets that need neighbor resolution.
  interface_timers.tick.send(now);
}
} // namespace xv::net

namespace xv::net
{
unsigned long
next_timer_deadline() {
  unsigned long next = interface_timers.next_deadline.send();
  auto include = [&](unsigned long at) {
    if (at < next)
    {
      next = at;
    }
  };
  include(ipv4_timers.next_deadline.send());
  include(dhcp_timers.next_deadline.send());
  include(socket_timers.next_deadline.send());
  return next;
}
} // namespace xv::net
