module;
#include "kernel/io/internet_socket.h"
export module xv.net:address;

export namespace xv::net
{
using Endpoint = xv::io::InternetEndpoint;

struct MacAddress
{
  unsigned char bytes[6]{};
};

struct Ipv4Address
{
  unsigned address = 0;
  unsigned prefix = 0;
  unsigned owner = 0;

  unsigned mask() const
  {
    return prefix && prefix <= 32 ? ~0U << (32 - prefix) : 0;
  }

  bool contains(unsigned value) const
  {
    return (value & mask()) == (address & mask());
  }
};
} // namespace xv::net
