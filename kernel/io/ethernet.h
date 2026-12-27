#pragma once

namespace xv::ethernet
{
class EthernetReceiver
{
public:
  virtual void receive_frame(void *page, unsigned length) = 0;
protected:
  ~EthernetReceiver() = default;
};
class EthernetDevice
{
public:
  virtual bool online() const = 0;
  virtual bool carrier() const { return online(); }
  virtual void mac_address(unsigned char *destination) const = 0;
  virtual bool transmit(void *page, unsigned length) = 0;
  virtual bool promiscuous(bool) { return false; }
protected:
  ~EthernetDevice() = default;
};
}
