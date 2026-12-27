module;
#include "kernel/core/support/intrusive_list.h"

module xv.net:registry;
import :socket;
import :udp;
import :tcp;
import :icmp;
import :platform;
import :internal_routes;

namespace xv::net
{
class InetSocket;
class TcpSocket;

class SocketRegistry final : public DatagramSink,
                             public TcpSegmentSink,
                             public IcmpEchoSink
{
public:

  constexpr SocketRegistry(Ipv4Services ipv4, UdpProtocol::SendDatagram udp,
                           TcpProtocol::SendSegment tcp, IcmpProtocol::SendEcho echo = {})
      : ip(ipv4), send_udp(udp), send_tcp(tcp), send_echo(echo)
  {
  }

  void initialize();
  Socket *create(int type, int protocol);
  void destroy(InetSocket &socket);
  bool port_used(unsigned protocol, unsigned short port,
                 const InetSocket *except = nullptr, unsigned local_address = 0) const;
  unsigned short ephemeral(unsigned protocol);
  unsigned initial_sequence();
  bool deliver(Packet &packet, Endpoint source, Endpoint destination, unsigned offset,
               unsigned length) override;
  bool deliver_echo(Packet &packet, const IpDatagram &datagram) override;
  void tick(unsigned long now);
  unsigned long next_deadline();
  bool deliver_segment(const TcpSegment &segment) override;
  TcpSocket *accept_child(TcpSocket &listener);
  bool has_ready_child(const TcpSocket &listener) const;
  void close_children(TcpSocket &listener);

  xv::sync::SpinLock &lock()
  {
    return lock_;
  }

  const Ipv4Services ip;
  const UdpProtocol::SendDatagram send_udp;
  const TcpProtocol::SendSegment send_tcp;
  const IcmpProtocol::SendEcho send_echo;

private:

  struct CreationFlow;

  struct DeliveryFlow;

  void add(InetSocket &socket);
  TcpSocket *create_tcp();
  TcpSocket *ready_child(const TcpSocket &listener) const;
  unsigned child_count(const TcpSocket &listener) const;
  xv::sync::SpinLock lock_;
  xv::support::IntrusiveList<InetSocket> sockets_;
  InetSocket *timer_next_ = nullptr, *timer_last_ = nullptr;
  bool ticking_ = false;
  unsigned short next_ephemeral_ = 49152;
  unsigned sequence_counter_ = 0x584e0000;
};

class InetSocket : public Socket, private xv::support::ListLinks<InetSocket>
{
  friend class SocketRegistry;
  friend class xv::support::IntrusiveList<InetSocket>;
  struct BindFlow;

public:

  constexpr InetSocket(SocketRegistry &registry, unsigned protocol)
      : registry_(registry), protocol_(protocol)
  {
  }

  int bind(Endpoint local) override;
  int listen(int backlog) override;
  Socket *accept(bool nonblocking, int &error) override;
  int shutdown(int how) override;
  Endpoint local() override;
  Endpoint peer() override;
  int error() override;

  unsigned protocol() const
  {
    return protocol_;
  }

  Endpoint bound() const
  {
    return local_;
  }

  virtual void destroy() = 0;

  virtual void tick(unsigned long)
  {
  }

  bool owned() const
  {
    return owned_;
  }

protected:

  int auto_bind(unsigned destination);
  void notify();
  void wait();
  SocketRegistry &registry_;
  const unsigned protocol_;
  Endpoint local_{}, peer_{};
  int error_ = 0;
  bool owned_ = true;
};

SocketRegistry &socket_registry();
} // namespace xv::net
