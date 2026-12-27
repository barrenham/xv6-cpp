module;
#include "kernel/core/support/placement_new.hpp"
module xv.net;
import :registry_create_flow;
import :registry_flows;
import :registry;
import :tcp_socket;
import :udp_socket;

namespace xv::net
{
void SocketRegistry::initialize()
{
  lock_.init("internet sockets");
}

void SocketRegistry::add(InetSocket &socket)
{
  if (!sockets_.push_back(socket))
    detail::fail("socket registry: duplicate registration");
}

void SocketRegistry::destroy(InetSocket &socket)
{
  if (&socket.registry_ != this || !socket.linked)
    return;
  // The timer walk can drop the lock between callbacks. Move its bookmarks
  // past a removed socket before releasing the socket's storage.
  if (timer_next_ == &socket)
    timer_next_ = timer_last_ == &socket ? nullptr : socket.next;
  if (timer_last_ == &socket)
    timer_last_ = timer_next_ ? socket.previous : nullptr;
  sockets_.erase(socket);
  socket.destroy();
}

Socket *SocketRegistry::create(int type, int protocol)
{
  CreationFlow::Context ctx{*this, type, protocol};
  (void)CreationFlow::Graph::run<0>(ctx);
  return ctx.result;
}

TcpSocket *SocketRegistry::create_tcp()
{
  CreationFlow::Context ctx{*this, 1, 6};
  (void)CreationFlow::TcpGraph::run<0>(ctx);
  return static_cast<TcpSocket *>(ctx.result);
}

bool SocketRegistry::port_used(unsigned protocol, unsigned short port,
                               const InetSocket *except, unsigned local_address) const
{
  if (protocol == 17 && port == 68)
  {
    return true;
  }
  for (auto *socket = sockets_.first(); socket; socket = socket->next)
  {
    if (socket != except && socket->protocol() == protocol &&
        socket->bound().port == port &&
        (!local_address || !socket->bound().address ||
         socket->bound().address == local_address))
    {
      return true;
    }
  }
  return false;
}

unsigned short SocketRegistry::ephemeral(unsigned protocol)
{
  for (unsigned tries = 0; tries < 16384; ++tries)
  {
    unsigned short candidate = next_ephemeral_++;
    if (next_ephemeral_ < 49152)
    {
      next_ephemeral_ = 49152;
    }
    if (!port_used(protocol, candidate))
    {
      return candidate;
    }
  }
  return 0;
}

unsigned SocketRegistry::initial_sequence()
{
  sequence_counter_ += 64001U;
  return sequence_counter_ + detail::milliseconds() * 250;
}

bool SocketRegistry::deliver(Packet &packet, Endpoint source, Endpoint destination,
                             unsigned offset, unsigned length)
{
  xv::sync::ScopedLock guard(lock_);
  for (auto *socket = sockets_.first(); socket; socket = socket->next)
  {
    if (socket->protocol() == 17 &&
        static_cast<DatagramSocket *>(socket)->deliver(packet, source, destination,
                                                       offset, length))
    {
      return true;
    }
  }
  return false;
}

bool SocketRegistry::deliver_echo(Packet &packet, const IpDatagram &d)
{
  auto identifier = wire::read16(packet.data() + d.offset + 4);
  xv::sync::ScopedLock guard(lock_);
  for (auto *socket = sockets_.first(); socket; socket = socket->next)
  {
    if (socket->protocol() == 1 &&
        static_cast<DatagramSocket *>(socket)->deliver(
            packet, {d.source, 0},
            {d.destination, static_cast<unsigned short>(identifier)}, d.offset,
            d.length))
    {
      return true;
    }
  }
  return false;
}

bool SocketRegistry::deliver_segment(const TcpSegment &segment)
{
  xv::sync::ScopedLock guard(lock_);
  DeliveryFlow::Context ctx{*this, segment, sockets_.first()};
  (void)DeliveryFlow::Graph::run<0>(ctx);
  return ctx.result;
}

unsigned SocketRegistry::child_count(const TcpSocket &listener) const
{
  unsigned count = 0;
  for (auto *socket = sockets_.first(); socket; socket = socket->next)
  {
    if (socket->protocol() == 6 &&
        static_cast<TcpSocket *>(socket)->listener_ == &listener)
    {
      ++count;
    }
  }
  return count;
}

TcpSocket *SocketRegistry::ready_child(const TcpSocket &listener) const
{
  for (auto *socket = sockets_.first(); socket; socket = socket->next)
  {
    if (socket->protocol() != 6)
    {
      continue;
    }
    auto *child = static_cast<TcpSocket *>(socket);
    if (child->listener_ == &listener && (child->state_ == TcpState::Established ||
                                          child->state_ == TcpState::CloseWait))
    {
      return child;
    }
  }
  return nullptr;
}

bool SocketRegistry::has_ready_child(const TcpSocket &listener) const
{
  return ready_child(listener) != nullptr;
}

TcpSocket *SocketRegistry::accept_child(TcpSocket &listener)
{
  auto *child = ready_child(listener);
  if (!child)
  {
    return nullptr;
  }
  child->owned_ = true;
  child->listener_ = nullptr;
  return child;
}

void SocketRegistry::close_children(TcpSocket &listener)
{
  for (auto *socket = sockets_.first(); socket; )
  {
    auto *next = socket->next;
    if (socket->protocol() == 6)
    {
      auto *child = static_cast<TcpSocket *>(socket);
      if (child->listener_ == &listener)
      {
        child->emit(20);
        destroy(*child);
      }
    }
    socket = next;
  }
}

void SocketRegistry::tick(unsigned long now)
{
  {
    xv::sync::ScopedLock guard(lock_);
    if (ticking_)
      return;
    ticking_ = true;
    // A pass only visits sockets that were present when it started.
    timer_next_ = sockets_.first();
    timer_last_ = sockets_.last();
  }
  for (;;)
  {
    xv::sync::ScopedLock guard(lock_);
    auto *socket = timer_next_;
    if (!socket)
    {
      ticking_ = false;
      return;
    }
    if (socket == timer_last_)
      timer_next_ = timer_last_ = nullptr;
    else
      timer_next_ = socket->next;
    socket->tick(now);
  }
}

Socket *create_socket(int type, int protocol)
{
  return socket_registry().create(type, protocol);
}
} // namespace xv::net

namespace xv::net
{
unsigned long SocketRegistry::next_deadline()
{
  xv::sync::ScopedLock guard(lock_);
  unsigned long next = ~0UL;
  for (auto *socket = sockets_.first(); socket; socket = socket->next)
  {
    if (socket->protocol() != 6)
    {
      continue;
    }
    auto at = static_cast<TcpSocket *>(socket)->next_deadline();
    if (at < next)
    {
      next = at;
    }
  }
  return next;
}
} // namespace xv::net
