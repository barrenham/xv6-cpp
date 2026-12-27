#include "user/runtime/ui.h"
#include "application.h"
#include "kernel/core/support/types.h"
#include "user/runtime/user.h"
#include "user/runtime/accounts.h"

extern "C" int
app_main(int argc, char **argv) {
  if (argc != 4 || (strcmp(argv[1], "-G") && strcmp(argv[1], "-aG")) ||
      account::memberships(argv[3], argv[2], !strcmp(argv[1], "-aG")) < 0)
  {
    ui::error("usermod: usage: usermod -G|-aG groups user (root required)\n");
    exit(1);
  }
  exit(0);
}
