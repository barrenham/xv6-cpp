export module xv.net:ethernet_interface;
export import xv.io;
import :interface;
import :arp;
import :internal_routes;

export namespace xv::net
{
class EthernetInterface : public NetworkInterface, private EthernetProtocol
{
public:

  constexpr EthernetInterface(unsigned id, const char *name, unsigned mtu = 1500,
                                       EthernetLayer::Access access = EthernetLayer::Access::Hardware)
      : NetworkInterface(id, name, mtu), link_(mtu, access), arp_(link_, *this),
        send_broadcast_(decltype(send_broadcast_)::to<&EthernetLayer::send_ip>(link_)),
        send_neighbor_(decltype(send_neighbor_)::to<&ArpCache::send>(arp_)) {
  }

  void initialize(xv::io::EthernetDevice &device);
  void reconnect(xv::io::EthernetDevice &device);

  xv::io::EthernetReceiver &
  receiver() {
    return link_;
  }

  const MacAddress *
  mac() const override {
    return &link_.mac();
  }

  bool
  carrier() const override {
    return link_.carrier();
  }

  Layer2Port *
  layer2() override {
    return &link_;
  }

  unsigned
  master() const override {
    return link_.master();
  }

  int transmit_bootstrap(Packet &packet) override;
  int transmit(Packet &packet, unsigned next_hop) override;

  bool
  neighbor(unsigned index, NeighborInfo &result) override {
    return arp_.neighbor(index, result);
  }

  void
  invalidate() override {
    arp_.clear();
  }

  unsigned long
  next_deadline() override {
    return arp_.next_deadline();
  }

  void
  tick(unsigned long now) override {
    arp_.tick(now);
  }

private:

  struct TransmitFlow;

  void receive(Packet &packet) override;
  EthernetLayer link_;
  ArpCache arp_;
  internal::Request<int(Packet &, const unsigned char *)> send_broadcast_;
  internal::Request<int(Packet &, unsigned)> send_neighbor_;
};
} // namespace xv::net
