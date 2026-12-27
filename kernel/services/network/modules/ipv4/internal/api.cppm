export module xv.net:ipv4;
export import :routing;
import :wire;
import :firewall_api;
import :reassembly;
import :internal_routes;

export namespace xv::net
{
struct IpDatagram
{
  unsigned source, destination, protocol, offset, length;
  NetworkInterface *interface;
};

class Ipv4Bootstrap
{
public:

  virtual bool receive_bootstrap(NetworkInterface &interface, Packet &packet,
                                 const IpDatagram &datagram) = 0;

protected:

  ~Ipv4Bootstrap() = default;
};

class IpProtocol
{
public:

  virtual void receive(Packet &packet, const IpDatagram &datagram) = 0;

protected:

  ~IpProtocol() = default;
};

class Ipv4Layer final : public IpReceiver
{
public:
  static constexpr unsigned HeaderSize = 20;

  constexpr Ipv4Layer(InterfaceRegistry &interfaces, RoutingTable &routes)
      : interfaces_(interfaces), lookup_(decltype(lookup_)::to<&RoutingTable::lookup>(routes))
  {
  }

  void initialize();

  void attach_filter(PacketFilter &filter)
  {
    filter_ = decltype(filter_)::to<&PacketFilter::accept>(filter);
  }

  void attach(unsigned protocol, IpProtocol &handler);

  void attach_bootstrap(Ipv4Bootstrap &handler)
  {
    bootstrap_ = decltype(bootstrap_)::to<&Ipv4Bootstrap::receive_bootstrap>(handler);
  }

  int send_bootstrap(NetworkInterface &interface, Packet &packet, unsigned source = 0);
  Packet allocate(unsigned length);
  int send(Packet &packet, unsigned destination, unsigned protocol, unsigned source = 0,
           const NetworkInterface *via = nullptr);
  unsigned source_for(unsigned destination, unsigned requested = 0,
                      const NetworkInterface *via = nullptr) const;
  unsigned mtu_for(unsigned destination, unsigned requested = 0) const;

  bool local(unsigned address) const
  {
    return interfaces_.owns(address);
  }

  void receive(NetworkInterface &interface, Packet &packet) override;
  void tick(unsigned long now);
  unsigned long next_deadline();

private:

  struct ReceiveFlow;
  struct SendFlow;

  void write_header(Packet &packet, unsigned source, unsigned destination,
                    unsigned protocol);
  bool output_allowed(const Packet &packet, const NetworkInterface &interface);

  struct Binding
  {
    unsigned protocol = 0;
    internal::Request<void(Packet &, const IpDatagram &)> handler;
  } handlers_[4]{};

  Ipv4Reassembly reassembly_;
  unsigned identification_ = 0;
  internal::Request<bool(FilterHook, const unsigned char *, unsigned, unsigned)> filter_;
  internal::Request<bool(NetworkInterface &, Packet &, const IpDatagram &)> bootstrap_;
  InterfaceRegistry &interfaces_;
  internal::Request<bool(unsigned, RouteSelection &, unsigned, const NetworkInterface *)> lookup_;
};

// Ports published by IPv4 for its transport and configuration clients.
struct Ipv4Services
{
  internal::Request<Packet(unsigned)> allocate;
  internal::Request<int(Packet &, unsigned, unsigned, unsigned, const NetworkInterface *)> transmit;
  internal::Request<unsigned(unsigned, unsigned, const NetworkInterface *)> source_for;
  internal::Request<unsigned(unsigned, unsigned)> mtu_for;
  internal::Request<bool(unsigned)> local;
  internal::Request<int(NetworkInterface &, Packet &, unsigned)> send_bootstrap;
  internal::Request<void(Ipv4Bootstrap &)> attach_bootstrap;

  static constexpr Ipv4Services connect(Ipv4Layer &ip)
  {
    return {decltype(allocate)::to<&Ipv4Layer::allocate>(ip),
            decltype(transmit)::to<&Ipv4Layer::send>(ip),
            decltype(source_for)::to<&Ipv4Layer::source_for>(ip),
            decltype(mtu_for)::to<&Ipv4Layer::mtu_for>(ip),
            decltype(local)::to<&Ipv4Layer::local>(ip),
            decltype(send_bootstrap)::to<&Ipv4Layer::send_bootstrap>(ip),
            decltype(attach_bootstrap)::to<&Ipv4Layer::attach_bootstrap>(ip)};
  }
};
} // namespace xv::net
