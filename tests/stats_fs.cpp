#include "kernel/io/driver_types.h"
import xv.device_routes;

namespace
{
xv::drivers::CharacterDevice *attached = nullptr;
unsigned major_number = 0;
}

extern "C" void wire_stats_device_route()
{
  xv::routes::publish_character.bind(
      [](const char *, unsigned major, unsigned, xv::drivers::CharacterDevice &device, unsigned) {
        major_number = major;
        attached = &device;
      });
}
extern "C" void *stats_attached_device() { return attached; }
extern "C" unsigned stats_attached_major() { return major_number; }
