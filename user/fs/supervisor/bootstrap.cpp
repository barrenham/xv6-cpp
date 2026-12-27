module;
#include "user/runtime/ui.h"
#include "user/runtime/user.h"
#include "kernel/io/stat.h"
#include "user/fs/supervisor/workspace.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/services/filesystem/boundary/abi/image_paths.h"
#include "kernel/services/filesystem/boundary/abi/mount.h"
#include "user/services/protocol.h"
#include "kernel/services/process/boundary/wait_status.h"
module xv.userfs.bootstrap;
import xv.userfs.catalog;
import xv.userfs.launcher;
import xv.userfs.manager;

namespace userfs::bootstrap
{
namespace
{
struct Mount
{
  char type[32]{}, path[128]{};
  unsigned mode = 0755;
};

struct Configuration
{
  char root[32] = "auto", root_source[32]{}, init[128] = XV_INIT_PATH;
  Mount mounts[16]{};
  unsigned count = 0;
};

[[noreturn]]
void
fatal(const char *message) {
  ui::error("fsboot: %s\n", message);
  if (getpid() != 1)
  {
    exit(1);
  }
  for (;;)
  {
    pause(1);
  }
}

bool
configuration(Configuration &out) {
  int fd = catalog::asset("boot.cfg");
  if (fd < 0)
  {
    return false;
  }

  struct Text
  {
    char bytes[4097];
  };

  detail::Workspace<Text> storage;
  if (!storage)
  {
    close(fd);
    return false;
  }
  auto &bytes = storage->bytes;
  int used = 0, n = 0;
  while (used < 4096 && (n = read(fd, bytes + used, 4096 - used)) > 0)
  {
    used += n;
  }
  close(fd);
  if (n < 0 || used == 4096)
  {
    return false;
  }
  bytes[used] = 0;
  for (char *line = bytes; *line;)
  {
    char *next = line;
    while (*next && *next != '\n')
    {
      ++next;
    }
    if (*next)
    {
      *next++ = 0;
    }
    if (!*line || *line == '#')
    {
      line = next;
      continue;
    }
    char *value = line;
    while (*value && *value != '=')
    {
      ++value;
    }
    if (!*value)
    {
      return false;
    }
    *value++ = 0;
    if (!strcmp(line, "root"))
    {
      if (!*value || strlen(value) >= sizeof(out.root))
      {
        return false;
      }
      strcpy(out.root, value);
    }
    else if (!strcmp(line, "root_source"))
    {
      if (!*value || strlen(value) >= sizeof(out.root_source))
        return false;
      strcpy(out.root_source, value);
    }
    else if (!strcmp(line, "init"))
    {
      if (*value != '/' || strlen(value) >= sizeof(out.init))
      {
        return false;
      }
      strcpy(out.init, value);
    }
    else if (!strcmp(line, "mount"))
    {
      if (out.count == 16)
      {
        return false;
      }
      auto &mount = out.mounts[out.count++];
      char *path = value;
      while (*path && *path != ':')
      {
        ++path;
      }
      if (!*path)
      {
        return false;
      }
      *path++ = 0;
      char *mode = path;
      while (*mode && *mode != ':')
      {
        ++mode;
      }
      if (!*mode)
      {
        return false;
      }
      *mode++ = 0;
      if (!*value || strlen(value) >= sizeof(mount.type) || *path != '/' ||
          strlen(path) >= sizeof(mount.path) || !catalog::mode(mode, mount.mode))
      {
        return false;
      }
      strcpy(mount.type, value);
      strcpy(mount.path, path);
    }
    else
    {
      return false;
    }
    line = next;
  }
  return true;
}

bool
bundled(const char *type, catalog::Plugin &out) {
  for (unsigned i = 0; catalog::bundled(i, out); ++i)
  {
    if (!strcmp(type, out.type) || !strcmp(type, out.alias))
    {
      return true;
    }
  }
  return false;
}

bool disk_backend(const char *type)
{
  return !strcmp(type, "ext3") || !strcmp(type, "xv6") || !strcmp(type, "ext4");
}

int
initialize(const char *path) {
  int pid = fork();
  if (pid < 0)
  {
    fatal("cannot fork init");
  }
  if (!pid)
  {
    for (int fd = 0; fd < 16; ++fd)
    {
      close(fd);
    }
    char *arguments[] = {const_cast<char *>(path), nullptr};
    exec(path, arguments);
    int console = open("/dev/console", O_RDWR);
    if (console == 0)
    {
      dup(0);
      dup(0);
    }
    fatal("cannot execute init");
  }
  return pid;
}
} // namespace

[[noreturn]]
void
run() {
  if (getpid() != 1)
  {
    fatal("must run as the bootstrap process");
  }

  struct State
  {
    Configuration config;
    catalog::Plugin plugin;
    int services[16]{};
  };

  detail::Workspace<State> storage;
  if (!storage)
  {
    fatal("configuration allocation failed");
  }
  auto *config = &storage->config;
  if (!configuration(*config))
  {
    fatal("invalid boot plugin configuration");
  }
  auto &root = storage->plugin;
  int root_pid = 0;
  if (!strcmp(config->root, "auto") || disk_backend(config->root))
  {
    close(3);
    if (mountfs(config->root, "/", config->root_source, nullptr) < 0)
    {
      fatal("cannot mount in-kernel root backend");
    }
    mount_info mounted{};
    if (mountinfo(0, &mounted) != 1) fatal("cannot describe root backend");
    ui::info("fsboot: %s mounted at /, kernel backend\n", mounted.type);
  }
  else
  {
    if (!bundled(config->root, root))
    {
      fatal("no root filesystem plugin matches the configuration");
    }
    int source;
    if (root.resource == catalog::Resource::Block && !config->root_source[0])
      source = 3;
    else
    {
      if (root.resource == catalog::Resource::Block)
        close(3);
      source = launcher::source(root, config->root_source);
    }
    if ((root.resource == catalog::Resource::File ||
         root.resource == catalog::Resource::Block) && source < 0)
    {
      fatal("root source unavailable");
    }
    root_pid = launcher::start(root, root.type, "/", source, true, root.mode);
    if (source >= 0 && source != 3) close(source);
    close(3);
    if (root_pid < 0) fatal("cannot mount root plugin");
  }
  if (chdir("/") < 0)
  {
    fatal("cannot select root cwd");
  }
  auto &boot_services = storage->services;
  for (unsigned i = 0; i < config->count; ++i)
  {
    auto &plugin = storage->plugin;
    const auto &entry = config->mounts[i];
    const bool memory = !strcmp(entry.type, "ramfs");
    const bool paths = !strcmp(entry.type, "kpaths");
    if (memory || paths || disk_backend(entry.type) || !strcmp(entry.type, "devfs") ||
        !strcmp(entry.type, "proc") || !strcmp(entry.type, "procfs"))
    {
      struct stat mountpoint{};
      if (paths && lstat(entry.path, &mountpoint) < 0 && mkdir(entry.path) < 0)
        fatal("cannot create kernel path mount point");
      char mode[] = "mode=0000";
      for (unsigned i = 0; i < 4; ++i) mode[8 - i] = '0' + ((entry.mode >> (3 * i)) & 7);
      if (mountfs(entry.type, entry.path, nullptr, memory ? mode : nullptr) < 0)
        fatal("cannot mount in-kernel boot backend");
      ui::info("fsboot: %s mounted at %s, kernel backend\n", entry.type, entry.path);
      continue;
    }
    if (!bundled(entry.type, plugin))
    {
      fatal("boot mount plugin missing");
    }
    int source = launcher::source(plugin);
    if ((plugin.resource == catalog::Resource::Block ||
         plugin.resource == catalog::Resource::File) &&
        source < 0)
    {
      fatal("boot mount source unavailable");
    }
    boot_services[i] =
        launcher::start(plugin, entry.type, entry.path, source, true, entry.mode);
    if (source >= 0)
    {
      close(source);
    }
    if (boot_services[i] < 0)
    {
      fatal("cannot mount boot plugin");
    }
  }
  int manager_pid = manager::start();
  if (manager_pid < 0)
  {
    fatal("cannot start mount manager");
  }
  close(4);
  auto register_core = [&]() {
    (void)services::register_external("rootfs", root_pid);
    (void)services::register_external("fs-mount-manager", manager_pid);
    (void)services::register_external("driver-autoload", 0);
    for (unsigned i = 0; i < config->count; ++i)
    {
      char name[32];
      unsigned used = 0;
      for (; used < 27 && config->mounts[i].type[used]; ++used)
      {
        name[used] = config->mounts[i].type[used];
      }
      name[used++] = '-';
      name[used++] = '0' + i / 10;
      name[used++] = '0' + i % 10;
      name[used] = 0;
      (void)services::register_external(name, boot_services[i]);
    }
  };
  int service_manager = services::launch_daemon();
  if (service_manager > 0)
  {
    register_core();
  }
  else
  {
    ui::error("fsboot: service manager unavailable; install/update /sbin/serviced\n");
  }
  int init = initialize(config->init);
  unsigned long manager_retry = 0;
  for (;;)
  {
    if (service_manager < 0 && clockticks() / 10000 >= manager_retry)
    {
      service_manager = services::launch_daemon();
      manager_retry = clockticks() / 10000 + 1000;
      if (service_manager > 0)
      {
        register_core();
        ui::error("fsboot: service manager restarted pid=%d\n", service_manager);
      }
    }
    int encoded = 0;
    int pid = waitpid(-1, &encoded, WNOHANG);
    int status = WIFSIGNALED(encoded) ? 128 + WTERMSIG(encoded) : WEXITSTATUS(encoded);
    if (pid == 0 || pid < 0)
    {
      poll(nullptr, 0, 100);
      continue;
    }
    if (pid == service_manager)
    {
      ui::error(
          "fsboot: service manager pid=%d exited status=%d; restarting with adoption\n",
          pid, status);
      service_manager = -1;
      manager_retry = clockticks() / 10000 + 100;
      continue;
    }
    if (pid == init)
    {
      ui::error("fsboot: init exited status=%d; restarting\n", status);
      init = initialize(config->init);
    }
    else
    {
      bool service = pid > 0 && (pid == root_pid || pid == manager_pid);
      for (unsigned i = 0; i < config->count; ++i)
      {
        service |= pid == boot_services[i];
      }
      if (service)
      {
        ui::error("fsboot: %s service pid=%d exited status=%d; unavailable\n",
                  pid == root_pid      ? "root"
                  : pid == manager_pid ? "mount manager"
                                       : "filesystem",
                  pid, status);
      }
    }
  }
}
} // namespace userfs::bootstrap
