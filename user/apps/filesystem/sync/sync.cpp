#include "application.h"
#include "kernel/core/support/types.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "user/runtime/user.h"

extern "C"
{

  int
  app_main(int argc, char *argv[]) {
    sync();
    exit(0);
  }
}
