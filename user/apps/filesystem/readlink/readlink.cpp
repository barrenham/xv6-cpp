#include "user/runtime/ui.h"
#include "application.h"
#include "kernel/core/support/types.h"
#include "kernel/core/support/param.h"
#include "user/runtime/user.h"

extern "C" int
app_main(int argc, char **argv) {
  static char path[MAXPATH];
  int n = argc == 2 ? readlink(argv[1], path, sizeof(path) - 1) : -1;
  if (n < 0)
  {
    ui::error("readlink: failed\n");
    exit(1);
  }
  path[n] = 0;
  printf("%s\n", path);
  exit(0);
}
