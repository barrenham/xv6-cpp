module xv.net:tcp;
import :ipv4;
import :internal_routes;

namespace xv::net
{
struct TcpSegment
{
  Endpoint source, destination;
  const unsigned char *data;
  unsigned length;
};

class TcpSegmentSink
{
public:

  virtual bool deliver_segment(const TcpSegment &segment) = 0;

protected:

  ~TcpSegmentSink() = default;
};

class TcpProtocol final : public IpProtocol
{
public:

  using SendSegment = internal::Request<int(Endpoint, Endpoint, unsigned, unsigned, unsigned,
                                            unsigned, const void *, unsigned)>;

  constexpr explicit TcpProtocol(Ipv4Services ip) : ip_(ip)
  {
  }

  void attach(TcpSegmentSink &sink)
  {
    sink_ = decltype(sink_)::to<&TcpSegmentSink::deliver_segment>(sink);
  }

  void receive(Packet &packet, const IpDatagram &datagram) override;
  int transmit(Endpoint local, Endpoint peer, unsigned sequence,
               unsigned acknowledgement, unsigned flags, unsigned window,
               const void *data, unsigned length);

  constexpr SendSegment send_route() { return SendSegment::to<&TcpProtocol::transmit>(*this); }

private:

  struct ReceiveFlow;
  struct TransmitFlow;

  Ipv4Services ip_;
  internal::Request<bool(const TcpSegment &)> sink_;
};
} // namespace xv::net
