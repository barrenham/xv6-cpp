module;
#include "kernel/io/internet_socket.h"
module xv.net;
import xv.routes;
import xv.socket_routes;
import xv.device_routes;
import xv.io;
import :socket_api;
import :interface;
import xv.print;

namespace xv::net
{
namespace
{
void boot_network()
{
  initialize();
  xv::print::printk("network: %s\n",
                    xv::routes::ethernet_online.send(xv::routes::ethernet_device.send(0)) ? "ready" : "not present");
  const auto &registry = interfaces();
  for (unsigned i = 0; i < registry.count(); ++i)
  {
    auto *interface = registry.at(i);
    xv::print::printk("net: %s mtu=%d %s\n", interface->name(), interface->mtu(),
                      interface->up() && interface->carrier() ? "up" : "down");
    for (unsigned n = 0; n < interface->address_count(); ++n)
    {
      auto address = interface->address(n);
      xv::print::printk("net: %s %d.%d.%d.%d/%d\n", interface->name(),
                        address.address >> 24, (address.address >> 16) & 255,
                        (address.address >> 8) & 255, address.address & 255, address.prefix);
    }
  }
}
}

void wire_timer_worker();

void wire_kernel_routes()
{
  using namespace xv::routes;
  ethernet_receive.bind([](xv::io::EthernetReceiver &receiver, void *page, unsigned length) {
    receiver.receive_frame(page, length);
  });
  network_boot.bind(boot_network);
  wire_timer_worker();
  start_network_timer.bind(start_timer_worker);
  network_control.bind(control);
  xv::routes::firewall_control.bind(xv::net::firewall_control);

  net_create_socket.bind([](int type, int protocol) -> xv::io::InternetSocket * {
    return create_socket(type, protocol);
  });
  net_socket_close.bind([](xv::io::InternetSocket &socket) { static_cast<Socket &>(socket).close(); });
  net_socket_read.bind([](xv::io::InternetSocket &socket, xv::io::Buffer buffer, int count) {
    return static_cast<Socket &>(socket).read(buffer, count);
  });
  net_socket_write.bind([](xv::io::InternetSocket &socket, xv::io::Buffer buffer, int count) {
    return static_cast<Socket &>(socket).write(buffer, count);
  });
  net_socket_poll.bind([](xv::io::InternetSocket &socket, xv::sync::PollTable *table) {
    return static_cast<Socket &>(socket).poll(table);
  });
  net_socket_stat.bind([](xv::io::InternetSocket &socket, xv::io::Metadata &metadata) {
    return static_cast<Socket &>(socket).stat(metadata);
  });
  net_socket_bind.bind([](xv::io::InternetSocket &socket, Endpoint local) {
    return static_cast<Socket &>(socket).bind(local);
  });
  net_socket_connect.bind([](xv::io::InternetSocket &socket, Endpoint peer, bool nonblocking) {
    return static_cast<Socket &>(socket).connect(peer, nonblocking);
  });
  net_socket_listen.bind([](xv::io::InternetSocket &socket, int backlog) {
    return static_cast<Socket &>(socket).listen(backlog);
  });
  net_socket_accept.bind([](xv::io::InternetSocket &socket, bool nonblocking, int &error) -> xv::io::InternetSocket * {
    return static_cast<Socket &>(socket).accept(nonblocking, error);
  });
  net_socket_send.bind([](xv::io::InternetSocket &socket, xv::io::Buffer buffer, unsigned count, const Endpoint *peer) {
    return static_cast<Socket &>(socket).send_to(buffer, count, peer);
  });
  net_socket_receive.bind([](xv::io::InternetSocket &socket, xv::io::Buffer buffer, unsigned count, Endpoint *peer) {
    return static_cast<Socket &>(socket).receive_from(buffer, count, peer);
  });
  net_socket_shutdown.bind([](xv::io::InternetSocket &socket, int how) {
    return static_cast<Socket &>(socket).shutdown(how);
  });
  net_socket_name.bind([](xv::io::InternetSocket &socket, bool peer) {
    auto &connection = static_cast<Socket &>(socket);
    return peer ? connection.peer() : connection.local();
  });
  net_socket_error.bind([](xv::io::InternetSocket &socket) { return static_cast<Socket &>(socket).error(); });
  net_socket_receive_timeout.bind([](xv::io::InternetSocket &socket, unsigned long milliseconds) {
    return static_cast<Socket &>(socket).set_receive_timeout(milliseconds);
  });
}
} // namespace xv::net
