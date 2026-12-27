export module xv.net:ethernet;
import xv.device_routes;
export import :port;
import :address;
import xv.io;
import :internal_routes;

namespace xv::net
{
class EthernetProtocol
{
public:

  virtual void receive(Packet &packet) = 0;

protected:

  ~EthernetProtocol() = default;
};

class EthernetLayer final : public xv::io::EthernetReceiver, public Layer2Port
{
public:

  enum class Access { Hardware, Local };

  constexpr explicit EthernetLayer(unsigned mtu, Access access = Access::Hardware)
      : mtu_(mtu), access_(access)
  {
  }

  void initialize(xv::io::EthernetDevice &device);

  const MacAddress &mac() const
  {
    return mac_;
  }

  bool carrier() const
  {
    return device_ && (access_ == Access::Local ? device_->carrier() : xv::routes::ethernet_carrier.send(*device_));
  }

  bool online() const
  {
    return device_ && (access_ == Access::Local ? device_->online() : xv::routes::ethernet_online.send(*device_));
  }

  unsigned frame_mtu() const override
  {
    return mtu_;
  }

  bool promiscuous(bool enable) override
  {
    return device_ && (access_ == Access::Local ? device_->promiscuous(enable)
                                                : xv::routes::ethernet_promiscuous.send(*device_, enable));
  }

  int transmit_frame(Packet &packet) override;
  int send_ip(Packet &packet, const unsigned char *destination);
  void attach(unsigned type, EthernetProtocol &protocol);
  int send(Packet &packet, const unsigned char *destination, unsigned type);
  void receive_frame(void *page, unsigned length) override;

private:

  struct EncapsulationFlow;

  struct ReceiveFlow;
  struct SendFlow;

  struct Binding
  {
    unsigned type = 0;
    internal::Request<void(Packet &)> protocol;
  } bindings_[4]{};

  xv::io::EthernetDevice *device_ = nullptr;
  MacAddress mac_{};
  unsigned mtu_;
  Access access_;
};
} // namespace xv::net
