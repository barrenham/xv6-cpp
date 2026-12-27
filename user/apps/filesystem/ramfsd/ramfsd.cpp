#include "user/runtime/ui.h"
#include "application.h"
#include "kernel/core/support/types.h"
#include "user/runtime/user.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
import xv.userfs.ramfs;

extern "C" int
app_main(int argc, char **argv) {
  bool registered = argc == 3 && !strcmp(argv[1], "--register");
  bool mounting = argc == 4 && !strcmp(argv[1], "--mount");
  if (!registered && !mounting)
  {
    ui::usage("usage: ramfsd --register type | ramfsd --mount type /mountpoint\n");
    exit(1);
  }
  userfs::MemoryBackend backend(userfs::heap_storage());
  int endpoint = backend.ready() ? userfs::register_backend(argv[2], backend) : -1;
  if (endpoint < 0 || (mounting && mount(argv[2], argv[3]) < 0))
  {
    if (endpoint >= 0)
    {
      close(endpoint);
    }
    ui::error("ramfsd: registration or mount failed\n");
    exit(1);
  }
  ui::success("ramfsd: %s %s pid=%d\n", mounting ? "mounted" : "registered", argv[2],
              getpid());
  int result = userfs::serve(endpoint, backend);
  close(endpoint);
  exit(result < 0);
}
