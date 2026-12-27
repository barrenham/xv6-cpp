#include "user/runtime/ui.h"
#include "application.h"
#include "kernel/core/support/types.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "user/runtime/user.h"

extern "C"
{

  char buf[512];

  void
  cat(int fd) {
    int n;

    while ((n = read(fd, buf, sizeof(buf))) > 0)
    {
      if (write(1, buf, n) != n)
      {
        ui::error("cat: write error\n");
        exit(1);
      }
    }
    if (n < 0)
    {
      ui::error("cat: read error\n");
      exit(1);
    }
  }

  int
  app_main(int argc, char *argv[]) {
    int fd, i;

    if (argc <= 1)
    {
      cat(0);
      exit(0);
    }

    for (i = 1; i < argc; i++)
    {
      if ((fd = open(argv[i], O_RDONLY)) < 0)
      {
        ui::error("cat: cannot open %s\n", argv[i]);
        exit(1);
      }
      cat(fd);
      close(fd);
    }
    exit(0);
  }
}
