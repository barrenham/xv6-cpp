#pragma once

namespace xv::io
{
class InternetSocket
{
protected:
  constexpr InternetSocket() = default;
  ~InternetSocket() = default;
};

struct InternetEndpoint
{
  unsigned address = 0;
  unsigned short port = 0;
};
}
