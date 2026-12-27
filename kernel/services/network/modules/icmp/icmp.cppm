module xv.net:icmp;
import :ipv4;
import :internal_routes;

namespace xv::net
{
class IcmpEchoSink
{
public:
  virtual bool deliver_echo(Packet &packet, const IpDatagram &datagram) = 0;
protected:
  ~IcmpEchoSink() = default;
};

class IcmpProtocol final : public IpProtocol
{
public:

  constexpr explicit IcmpProtocol(Ipv4Services ip) : ip_(ip)
  {
  }

  void attach(IcmpEchoSink &sink) { sink_ = decltype(sink_)::to<&IcmpEchoSink::deliver_echo>(sink); }
  static constexpr unsigned EchoHeaderSize = 8, MaxEchoSize = 1472;
  int send_echo(Packet &packet, Endpoint source, Endpoint destination);
  void receive(Packet &packet, const IpDatagram &datagram) override;
  void unreachable(Packet &packet, const IpDatagram &datagram);

  using SendEcho = internal::Request<int(Packet &, Endpoint, Endpoint)>;
  using Unreachable = internal::Request<void(Packet &, const IpDatagram &)>;

  constexpr SendEcho echo_route() { return SendEcho::to<&IcmpProtocol::send_echo>(*this); }
  constexpr Unreachable unreachable_route() { return Unreachable::to<&IcmpProtocol::unreachable>(*this); }

private:

  struct ReplyFlow;

  Ipv4Services ip_;
  internal::Request<bool(Packet &, const IpDatagram &)> sink_;
};
} // namespace xv::net
