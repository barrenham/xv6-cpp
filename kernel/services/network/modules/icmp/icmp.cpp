module;
#include "kernel/services/network/boundary/abi/errno.h"
module xv.net;
import :icmp;
import :icmp_reply_flow;

namespace xv::net
{
void IcmpProtocol::receive(Packet &packet, const IpDatagram &d)
{
  auto *data = packet.data() + d.offset;
  if (sink_ && d.length >= 8 && data[0] == 0 && data[1] == 0 &&
      ip_.local.send(d.destination) && wire::sum(data, d.length) == 0xffff)
  {
    (void)sink_.send(packet, d);
    return;
  }
  ReplyFlow::Context ctx{*this, packet, d};
  (void)ReplyFlow::EchoGraph::run<0>(ctx);
}

int IcmpProtocol::send_echo(Packet &packet, Endpoint source, Endpoint destination)
{
  if (packet.size() < Ipv4Layer::HeaderSize + EchoHeaderSize ||
      packet.size() > Ipv4Layer::HeaderSize + MaxEchoSize)
    return -EMSGSIZE;
  auto *echo = packet.data() + Ipv4Layer::HeaderSize;
  const unsigned length = packet.size() - Ipv4Layer::HeaderSize;
  if (echo[0] != 8 || echo[1] != 0)
    return -EINVAL;
  wire::write16(echo + 4, source.port);
  wire::write16(echo + 2, 0);
  wire::write16(echo + 2, ~wire::sum(echo, length));
  return ip_.transmit.send(packet, destination.address, 1, source.address, nullptr);
}

void IcmpProtocol::unreachable(Packet &packet, const IpDatagram &d)
{
  ReplyFlow::Context ctx{*this, packet, d};
  (void)ReplyFlow::UnreachableGraph::run<0>(ctx);
}
} // namespace xv::net
