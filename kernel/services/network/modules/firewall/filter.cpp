module;
#include "kernel/services/network/modules/firewall/decoder.h"
#include "kernel/services/network/modules/firewall/engine.h"
module xv.net;
import :filter_accept_flow;
import :filter;
import :platform;
import xv.routes;

namespace xv::net
{
void Firewall::initialize()
{
  lock_.init("IPv4 filter");
  if (!engine_.initialize(detail::allocate_page, detail::free_page))
    detail::fail("IPv4 filter: cannot allocate rule tables");
}

int Firewall::execute(unsigned operation, firewall_request &request)
{
  filter::Engine::Label label;
  if (operation == FW_NEW_CHAIN && filter::name_valid(request.chain) &&
      xv::routes::characters_copy_bytes.send(request.chain, sizeof(request.chain), label.handle)
          == xv::characters::Status::Ok)
    label.data = xv::routes::characters_view.send(label.handle, 0).data;
  int result;
  {
    xv::sync::ScopedLock guard(lock_);
    result = engine_.execute(operation, request, label);
  }
  if (label.handle)
    xv::routes::characters_release.send(label.handle);
  return result;
}

bool Firewall::accept(FilterHook hook, const unsigned char *data, unsigned size,
                      unsigned interface)
{
  AcceptFlow::Context ctx{*this, hook, data, size, interface};
  (void)AcceptFlow::Graph::run<0>(ctx);
  return ctx.result;
}
} // namespace xv::net
