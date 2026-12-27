import xv.events;
import xv.drivers;
import xv.device_routes;
import xv.object_routes;
import xv.io;
import xv.plugins;
#include <cstring>
#include "kernel/drivers/boundary/device_receivers.h"
extern "C" int run_cache_profile();
void wire_characters_for_test();
int run_characters_contract();
extern "C" int run_fs_contracts(const char *);

int
main(int argc, char **argv) {
  wire_characters_for_test();
  if (argc == 2 && !std::strcmp(argv[1], "--characters"))
    return run_characters_contract();
  xv::events::initialize();
  xv::plugins::initialize();
  xv::routes::open_named_pty.bind(xv::drivers::open_named_pty);
  xv::drivers::detail::wire_storage_operations();
  xv::routes::wire_object_operations();
  if (argc == 2 && !std::strcmp(argv[1], "--cache-profile"))
  {
    return run_cache_profile();
  }
  return run_fs_contracts(nullptr);
}
