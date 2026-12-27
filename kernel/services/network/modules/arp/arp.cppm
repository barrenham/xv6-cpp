export module xv.net:arp;
import :ethernet;
import :interface;
import xv.sync;
import :internal_routes;

namespace xv::net
{
class ArpCache final : public EthernetProtocol
{
public:

  constexpr ArpCache(EthernetLayer &link, const NetworkInterface &interface)
      : send_ip_(decltype(send_ip_)::to<&EthernetLayer::send_ip>(link)),
        send_frame_(decltype(send_frame_)::to<&EthernetLayer::send>(link)),
        mac_(decltype(mac_)::to<&EthernetLayer::mac>(link)), interface_(interface)
  {
  }

  void initialize();
  int send(Packet &packet, unsigned next_hop);
  void receive(Packet &packet) override;
  void tick(unsigned long now);
  unsigned long next_deadline();
  bool neighbor(unsigned index, NeighborInfo &result);
  void clear();

private:

  struct RequestFlow;

  struct SendFlow;
  struct ReceiveFlow;
  struct TickFlow;

  void request(unsigned address);

  struct Neighbor
  {
    unsigned address = 0;
    unsigned char mac[6]{};
    unsigned long expires = 0;
  } entries_[16]{};

  struct Pending
  {
    void *page = nullptr;
    unsigned length = 0, address = 0, retries = 0;
    unsigned long deadline = 0;
    unsigned generation = 0;
    Packet::Context context{};
  } pending_[8]{};

  xv::sync::SpinLock lock_;
  internal::Request<int(Packet &, const unsigned char *)> send_ip_;
  internal::Request<int(Packet &, const unsigned char *, unsigned)> send_frame_;
  internal::Request<const MacAddress &()> mac_;
  const NetworkInterface &interface_;
};
} // namespace xv::net
