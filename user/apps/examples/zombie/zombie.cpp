#include "application.h"
// Create a zombie process that
// must be reparented at exit.

#include "kernel/core/support/types.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "user/runtime/user.h"

extern "C"
{

  int
  app_main(void) {
    if (fork() > 0)
    {
      pause(5); // Let child exit before parent.
    }
    exit(0);
  }
}
