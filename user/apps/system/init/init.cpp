#include "user/runtime/ui.h"
#include "application.h"
#include "kernel/services/filesystem/boundary/abi/image_paths.h"
// init: The initial user-level program

#include "kernel/core/support/types.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "user/runtime/user.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "user/runtime/accounts.h"
#include "kernel/io/termios.h"

extern "C"
{

  char *argv[] = {"login", 0};

  int
  app_main(void) {
    int pid, wpid;
    setenv("PATH", XV_DEFAULT_PATH, 0);
    setenv("HOME", "/root", 0);
    setenv("USER", "root", 0);
    setenv("SHELL", XV_SHELL_PATH, 0);

    if (open("/dev/console", O_RDWR) != 0)
    {
      exit(1);
    }
    dup(0); // stdout
    dup(0); // stderr
    if (!account::initialize())
    {
      ui::error("init: account setup failed\n");
      exit(1);
    }

    int state = account::password_state();
    if (state < 0)
    {
      ui::error("init: invalid shadow database\n");
      exit(1);
    }
    if (!state)
    {
      ui::heading("First boot: set the root password (8..63 bytes).\n");
      while (!account::change_password("root"))
      {
      }
    }
    termios settings{};
    bool terminal = tcgetattr(0, &settings) == 0;
    for (;;)
    {
      if (terminal)
      {
        tcsetattr(0, TCSAFLUSH, &settings);
      }
      ui::info("init: starting login\n");
      pid = fork();
      if (pid < 0)
      {
        ui::warning("init: fork failed\n");
        exit(1);
      }
      if (pid == 0)
      {
        exec("/bin/login", argv);
        ui::warning("init: exec login failed\n");
        exit(1);
      }

      for (;;)
      {
        // wait() returns if the login shell exits,
        // or if a parentless process exits.
        wpid = wait((int *)0);
        if (wpid == pid)
        {
          // The login shell exited; return to the login screen.
          break;
        }
        else if (wpid < 0)
        {
          ui::warning("init: wait returned an error\n");
          exit(1);
        }
        else
        {
          // it was a parentless process; do nothing.
        }
      }
    }
  }
}
