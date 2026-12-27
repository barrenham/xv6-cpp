module;
#include "kernel/services/network/boundary/abi/errno.h"
#include "kernel/services/filesystem/boundary/abi/poll.h"
module xv.net;
import :platform;
import :udp_socket_edges;
import :udp_socket_flows;
import :udp_socket;

namespace xv::net
{
int DatagramSocket::connect(Endpoint peer, bool)
{
  ConnectFlow::Context ctx{*this, peer};
  (void)ConnectFlow::Graph::run<0>(ctx);
  return ctx.result;
}

int DatagramSocket::read(xv::io::Buffer destination, int count)
{
  return count < 0 ? -1 : receive_from(destination, count, nullptr);
}

int DatagramSocket::write(xv::io::Buffer source, int count)
{
  return count < 0 ? -1 : send_to(source, count, nullptr);
}

int DatagramSocket::send_to(xv::io::Buffer data, unsigned length,
                       const Endpoint *destination)
{
  SendFlow::Context ctx{*this, data, length, destination};
  (void)SendFlow::Graph::run<0>(ctx);
  return ctx.result;
}

bool DatagramSocket::deliver(Packet &packet, Endpoint source, Endpoint destination,
                        unsigned offset, unsigned length)
{
  DeliveryFlow::Context ctx{*this, packet, source, destination, offset, length};
  (void)DeliveryFlow::Graph::run<0>(ctx);
  return ctx.result;
}

int DatagramSocket::receive_from(xv::io::Buffer data, unsigned length, Endpoint *peer)
{
  registry_.lock().acquire();
  const auto deadline = receive_timeout_ ? detail::milliseconds() + receive_timeout_ + 1 : 0;
  ReceiveFlow::Context ctx{*this, data, length, peer, deadline};
  (void)ReceiveFlow::Graph::run<0>(ctx);
  return ctx.result;
}

int DatagramSocket::set_receive_timeout(unsigned long milliseconds)
{
  xv::sync::ScopedLock guard(registry_.lock());
  receive_timeout_ = milliseconds;
  return 0;
}

unsigned DatagramSocket::poll(xv::sync::PollTable *table)
{
  xv::sync::ScopedLock guard(registry_.lock());
  if (table)
  {
    table->watch(this);
  }
  return POLLOUT | (count_ ? POLLIN : 0);
}

void DatagramSocket::close()
{
  xv::sync::ScopedLock guard(registry_.lock());
  registry_.destroy(*this);
}

void DatagramSocket::destroy()
{
  for (auto &message : messages_)
  {
    if (message.page)
    {
      detail::free_page(message.page);
    }
  }
  this->~DatagramSocket();
  detail::free_page(this);
}
} // namespace xv::net
