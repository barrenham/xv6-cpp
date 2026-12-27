module;
#include "kernel/io/ipc_types.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/services/process/boundary/execution.h"
#include "kernel/syscalls/boundary/boot_plugin.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/io/plugins.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/sys_extensions.h"
#include "kernel/services/network/boundary/abi/socket.h"
export module xv.syscall.extensions;
import xv.syscall.registry;
import xv.memory_routes;
import xv.kernel_services;
import xv.routes;
import xv.object_routes;
import xv.plugin_routes;

import xv.syscall.arguments;
import xv.io;
import xv.sync;

namespace xv::syscall
{
static unsigned long sys_extension();

namespace
{
struct Extension
{
  xv::sync::SleepLock lock;
  xv::fs::File *socket = nullptr;
  xv::plugins::Handle plugin = 0;
  unsigned long sequence = 0;

  xv::ipc::LocalSocket *endpoint() const
  {
    return xv::routes::ipc_query_local_socket.send(xv::routes::fs_file_object.send(socket));
  }

  void retire(unsigned number)
  {
    withdraw_extension(number);
    auto *file = socket;
    socket = nullptr;
    xv::routes::plugins_remove.send(plugin);
    plugin = 0;
    xv::routes::fs_file_release.send(file);
  }
};

constinit Extension extensions[xv::sysext::Count]{};

Extension *
find_extension(unsigned number)
{
  return number - xv::sysext::First < xv::sysext::Count
             ? &extensions[number - xv::sysext::First]
             : nullptr;
}

int
bind_extension(Extension &extension, unsigned number)
{
  auto *client = xv::routes::fs_file_allocate.send();
  auto *server = xv::routes::fs_file_allocate.send();
  if (!client || !server)
  {
    if (client)
      xv::routes::fs_file_release.send(client);
    if (server)
      xv::routes::fs_file_release.send(server);
    return -ENFILE;
  }
  xv::io::IoObject *sockets[2]{};
  if (!xv::routes::ipc_socket_pair.send(SOCK_SEQPACKET, sockets))
  {
    xv::routes::fs_file_release.send(client);
    xv::routes::fs_file_release.send(server);
    return -ENOMEM;
  }
  xv::routes::fs_file_bind_ipc_object.send(*client, *sockets[0], false, true, true);
  xv::routes::fs_file_bind_ipc_object.send(*server, *sockets[1], false, true, true);
  xv::routes::ipc_local_attach_file.send(*xv::routes::ipc_query_local_socket.send(sockets[0]), client);
  xv::routes::ipc_local_attach_file.send(*xv::routes::ipc_query_local_socket.send(sockets[1]), server);

  char name[5] = {};
  unsigned digits = number;
  for (int i = 3; i >= 0; --i)
  {
    name[i] = '0' + digits % 10;
    digits /= 10;
  }
  auto plugin = xv::routes::plugins_add.send("syscall", name, xv::sysext::Version,
                                 xv::plugins::Phase::Runtime);
  auto operation = xv::routes::plugins_begin.send(plugin, nullptr, 0);
  if (!operation)
  {
    xv::routes::plugins_remove.send(plugin);
    xv::routes::fs_file_release.send(client);
    xv::routes::fs_file_release.send(server);
    return -ENOSPC;
  }

  const bool published = publish_extension(number, sys_extension);
  int fd = published
      ? xv::routes::install_current_fd(server, FD_CLOEXEC)
      : -EADDRINUSE;
  xv::routes::plugins_complete.send(operation, fd >= 0);
  if (fd < 0)
  {
    if (published)
      withdraw_extension(number);
    xv::routes::plugins_remove.send(plugin);
    xv::routes::fs_file_release.send(client);
    xv::routes::fs_file_release.send(server);
    return published ? -EMFILE : fd;
  }
  extension.socket = client;
  extension.plugin = plugin;
  return fd;
}
} // namespace

static bool
initialize_extensions()
{
  for (auto &extension : extensions)
    extension.lock.init("syscall extension");
  return true;
}

unsigned long
sys_pluginctl()
{
  int operation;
  unsigned long argument, destination;
  argument_integer(0, &operation);
  argument_address(1, &argument);
  argument_address(2, &destination);
  auto &memory = xv::routes::process_memory();
  if (operation == xv::plugins::Query)
  {
    xv::plugins::Info info{};
    if (argument > ~0U || !xv::routes::plugins_info.send(argument, info))
      return 0;
    return xv::routes::vm_copy_out.send(memory, destination, &info, sizeof(info)) < 0 ? -EFAULT : 1;
  }
  if (operation == xv::plugins::ReadEvent)
  {
    xv::plugins::Event event{};
    if (!xv::routes::plugins_event_after.send(argument, event))
      return 0;
    return xv::routes::vm_copy_out.send(memory, destination, &event, sizeof(event)) < 0 ? -EFAULT : 1;
  }
  return -EINVAL;
}

unsigned long
sys_sysexctl()
{
  if (xv::routes::process_credentials_snapshot.send().effective_uid)
    return -EPERM;
  int command, number, version;
  argument_integer(0, &command);
  argument_integer(1, &number);
  argument_integer(2, &version);
  auto *extension = find_extension(number);
  if (!extension || version != xv::sysext::Version ||
      (command != xv::sysext::Bind && command != xv::sysext::Unbind))
    return -EINVAL;
  if (!extension->lock.try_acquire())
    return -EBUSY;
  xv::sync::ScopedLock guard(extension->lock, xv::sync::adopt_lock);
  if (command == xv::sysext::Unbind)
  {
    if (!extension->socket)
      return -ENOENT;
    extension->retire(number);
    return 0;
  }
  if (extension->socket)
  {
    if (xv::routes::ipc_local_connected.send(*extension->endpoint()))
      return -EADDRINUSE;
    extension->retire(number);
  }
  return bind_extension(*extension, number);
}

static unsigned long
sys_extension()
{
  const auto arguments = xv::routes::process_syscall_arguments.send();
  const unsigned number = static_cast<unsigned>(arguments.number);
  auto *extension = find_extension(number);
  if (!extension)
    return -ENOSYS;
  if (!extension->lock.try_acquire())
    return -EBUSY;
  xv::sync::ScopedLock guard(extension->lock, xv::sync::adopt_lock);
  if (!extension->socket)
    return -ENOSYS;
  auto *socket = extension->endpoint();
  if (!xv::routes::ipc_local_connected.send(*socket))
  {
    extension->retire(number);
    return -ENOSYS;
  }

  xv::sysext::Request request{.number = number,
                             .pid = static_cast<unsigned>(xv::routes::process_task_id.send()),
                             .uid = xv::routes::process_credentials_snapshot.send().effective_uid,
                             .id = ++extension->sequence,
                             .arguments = {arguments.values[0], arguments.values[1], arguments.values[2],
                                           arguments.values[3], arguments.values[4], arguments.values[5]}};
  iovec outgoing{&request, sizeof(request)};
  constexpr unsigned long TimeoutMs = 5000;
  unsigned long deadline = xv::routes::timer_clock_ticks.send() / 10000 + TimeoutMs;
  int result = xv::routes::ipc_local_send.send(*socket, &outgoing, 1, false, 0, {}, deadline);
  if (result == sizeof(request))
  {
    xv::sysext::Response response;
    iovec incoming{&response, sizeof(response)};
    xv::ipc::Rights rights{};
    unsigned flags = 0;
    result = xv::routes::ipc_local_receive.send(*socket, &incoming, 1, false, 0, rights, flags, deadline);
    const bool valid = result == sizeof(response) && flags == MSG_EOR && !rights.count &&
                       response.version == xv::sysext::Version &&
                       !response.reserved && response.id == request.id;
    xv::routes::ipc_release_rights.send(rights);
    if (valid)
      return response.result;
  }
  extension->retire(number);
  return result < 0 ? result : -EIO;
}

XV_BOOT_SYSCALL(pluginctl)
XV_BOOT_SYSCALL(sysexctl, 0, initialize_extensions)
} // namespace xv::syscall
