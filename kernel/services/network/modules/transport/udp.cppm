module xv.net:udp;
import :ipv4;
import :internal_routes;

namespace xv::net
{
class DatagramSink
{
public:

  virtual bool deliver(Packet &packet, Endpoint source, Endpoint destination,
                       unsigned offset, unsigned length) = 0;

protected:

  ~DatagramSink() = default;
};

class UdpProtocol final : public IpProtocol
{
public:

  using SendDatagram = internal::Request<int(Endpoint, Endpoint, const void *, unsigned)>;

  constexpr UdpProtocol(Ipv4Services ip, internal::Request<void(Packet &, const IpDatagram &)> unreachable)
      : ip_(ip), unreachable_(unreachable)
  {
  }

  void attach(DatagramSink &sink);
  void receive(Packet &packet, const IpDatagram &datagram) override;
  int send(Endpoint source, Endpoint destination, const void *data, unsigned length);

  constexpr SendDatagram send_route() { return SendDatagram::to<&UdpProtocol::send>(*this); }

private:

  struct ReceiveFlow;
  struct SendFlow;

  Ipv4Services ip_;
  internal::Request<void(Packet &, const IpDatagram &)> unreachable_;
  internal::Request<bool(Packet &, Endpoint, Endpoint, unsigned, unsigned)> sink_;
};
} // namespace xv::net
