module;
#include "codecs.h"
#include "kernel/io/plugins.h"

module xv.drivers;

import xv.plugin_routes;
import xv.routes;
import xv.print;

namespace xv::drivers
{
namespace
{
using namespace xv::characters;

constexpr unsigned Count = unsigned(Encoding::Gb18030) + 1;
constinit xv::plugins::Handle active[Count]{};

bool available(Encoding encoding)
{
  const auto index = unsigned(encoding);
  return index < Count && active[index] != 0;
}

void initialize_charsets()
{
  for (unsigned index = unsigned(Encoding::Utf8); index < Count; ++index)
  {
    const auto encoding = static_cast<Encoding>(index);
    const auto plugin = xv::routes::plugins_add.send("charset", charset::name(encoding), 1,
                                                     xv::plugins::Phase::Builtin);
    const auto operation = plugin ? xv::routes::plugins_begin.send(plugin, nullptr, 0)
                                  : xv::plugins::Operation{};
    if (!operation || !xv::routes::plugins_complete.send(operation, true))
      xv::print::panic("charset: registration failed");
    active[index] = plugin;
  }
}
}

void wire_charset_routes()
{
  xv::routes::drivers_initialize_charsets.bind(initialize_charsets);
  xv::routes::drivers_charset_available.bind(available);
  xv::routes::drivers_charset_decode.bind([](Encoding encoding, View input) {
    return available(encoding) ? charset::decode(encoding, input) : Scalar{Status::InvalidEncoding};
  });
  xv::routes::drivers_charset_encode.bind([](Encoding encoding, unsigned scalar) {
    return available(encoding) ? charset::encode(encoding, scalar) : Encoded{Status::InvalidEncoding};
  });
}
}
