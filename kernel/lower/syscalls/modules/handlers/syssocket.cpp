module;
#include "kernel/io/ipc_types.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/services/network/boundary/abi/errno.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/time.h"
#include "kernel/io/internet_socket.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/services/network/boundary/abi/socket.h"
#include "kernel/core/support/flow.h"
export module xv.syscall.sockets;
import xv.memory_routes;
import xv.kernel_services;
import xv.object_routes;
import xv.syscall.arguments;
import xv.socket_routes;
import xv.io;

namespace xv::syscall
{
namespace
{
xv::io::InternetSocket *socket_argument(xv::fs::File **file = nullptr)
{
  int fd;
  argument_integer(0, &fd);
  auto *f = xv::routes::process_pin_current_file.from_lower(fd);
  if (file)
  {
    *file = f;
  }
  return xv::routes::fs_file_network_socket.from_lower(f);
}

xv::ipc::LocalSocket *
local_argument() {
  int descriptor;
  argument_integer(0, &descriptor);
  return xv::routes::ipc_query_local_socket.from_lower(
      xv::routes::fs_file_object.from_lower(xv::routes::process_pin_current_file.from_lower(descriptor)));
}

int
socket_argument_error() {
  int descriptor;
  argument_integer(0, &descriptor);
  return xv::routes::process_pin_current_file.from_lower(descriptor) ? -ENOTSOCK : -EBADF;
}

int
unix_path(unsigned long address, int length, sockaddr_un &value) {
  if (length <= int(sizeof(value.sun_family)) || length > int(sizeof(value)))
  { return -EINVAL; }
  value = {};
  if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), &value, address, unsigned(length)) < 0)
  { return -EFAULT; }
  if (value.sun_family != AF_UNIX) { return -EAFNOSUPPORT; }
  if (!value.sun_path[0]) { return -EOPNOTSUPP; } // Abstract names are not pathname sockets.
  for (unsigned i = 0; i < sizeof(value.sun_path); ++i)
  { if (!value.sun_path[i]) { return 0; } }
  return -ENAMETOOLONG;
}

int
unix_name(unsigned long address, unsigned long length, xv::ipc::LocalSocket &socket,
          bool peer) {
  socklen_t capacity;
  auto &memory = xv::routes::process_memory_from_lower();
  if (!address || !length || xv::routes::vm_copy_in.from_lower(memory, &capacity, length, sizeof(capacity)) < 0)
  { return -EFAULT; }
  sockaddr_un value{};
  value.sun_family = AF_UNIX;
  int error = xv::routes::ipc_local_address.from_lower(socket, peer, value.sun_path);
  if (error) { return error; }
  socklen_t actual = sizeof(value.sun_family);
  if (value.sun_path[0])
  {
    unsigned bytes = 0;
    while (bytes < sizeof(value.sun_path) && value.sun_path[bytes]) { ++bytes; }
    actual += bytes + 1;
  }
  if (capacity > actual) { capacity = actual; }
  if (xv::routes::vm_copy_out.from_lower(memory, address, &value, capacity) < 0 ||
      xv::routes::vm_copy_out.from_lower(memory, length, &actual, sizeof(actual)) < 0)
  { return -EFAULT; }
  return 0;
}

int
install_local(xv::io::IoObject *object, unsigned options) {
  auto *file = xv::routes::fs_file_allocate.from_lower();
  if (!file) { xv::routes::ipc_close_endpoint.from_lower(*object); return -ENFILE; }
  xv::routes::fs_file_bind_ipc_object.from_lower(*file, *object, options & SOCK_NONBLOCK, true, true);
  xv::routes::ipc_local_attach_file.from_lower(*xv::routes::ipc_query_local_socket.from_lower(object), file);
  int descriptor = xv::routes::install_current_fd_from_lower(
      file, options & SOCK_CLOEXEC ? FD_CLOEXEC : 0);
  if (descriptor < 0) { xv::routes::fs_file_release.from_lower(file); return -EMFILE; }
  return descriptor;
}
namespace flow = xv::flow;
struct SocketInstallFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    bool nonblocking;
    xv::fs::File *file = nullptr;
    int descriptor = -1;
  };

  static bool allocate(Context &c) noexcept
  {
    c.file = xv::routes::fs_file_allocate.from_lower();
    return c.file;
  }
  static void close(Context &c) noexcept { xv::routes::net_socket_close.from_lower(*c.socket); }
  static void bind(Context &c) noexcept
  {
    xv::routes::fs_file_bind_network_socket.from_lower(*c.file, *c.socket, c.nonblocking);
  }
  static bool install(Context &c) noexcept
  {
    c.descriptor = xv::routes::install_current_fd_from_lower(c.file);
    return c.descriptor >= 0;
  }
  static void release(Context &c) noexcept { xv::routes::fs_file_release.from_lower(c.file); }
  struct Allocate;
  struct Bind;
  struct Install;
  struct Release;
  struct Close;
  using Graph =
      flow::graph<Allocate,
                  flow::types<flow::node<Allocate, flow::noop,
                                         flow::branch<flow::condition<&allocate>,
                                                      flow::go<Bind>, flow::go<Close>>>,
                              flow::node<Bind, flow::action<&bind>, flow::go<Install>>,
                              flow::node<Install, flow::noop,
                                         flow::branch<flow::condition<&install>,
                                                      flow::stop, flow::go<Release>>>,
                              flow::node<Release, flow::action<&release>, flow::stop>,
                              flow::node<Close, flow::action<&close>, flow::stop>>>;
};
struct SocketAddressFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    unsigned long address, length;
    xv::io::InternetEndpoint endpoint;
    socklen_t &capacity;
    sockaddr_in &value;
    socklen_t actual = sizeof(sockaddr_in);
    int result = -1;
  };

  static bool capacity(Context &c) noexcept
  {
    return xv::routes::vm_copy_in.from_lower(c.memory, &c.capacity, c.length, sizeof(c.capacity)) >= 0;
  }
  static void prepare(Context &c) noexcept
  {
    c.value = {};
    c.value.sin_family = AF_INET;
    c.value.sin_port = htons(c.endpoint.port);
    c.value.sin_addr.s_addr = htonl(c.endpoint.address);
    if (c.capacity > c.actual)
    {
      c.capacity = c.actual;
    }
  }
  static bool copy_address(Context &c) noexcept
  {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.address, &c.value, c.capacity) >= 0;
  }
  static bool copy_length(Context &c) noexcept
  {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.length, &c.actual, sizeof(c.actual)) >= 0;
  }
  static void success(Context &c) noexcept { c.result = 0; }
  struct Capacity;
  struct Prepare;
  struct Address;
  struct Length;
  struct Success;
  using Graph = flow::graph<
      Capacity,
      flow::types<flow::node<Capacity, flow::noop,
                             flow::branch<flow::condition<&capacity>, flow::go<Prepare>,
                                          flow::stop>>,
                  flow::node<Prepare, flow::action<&prepare>, flow::go<Address>>,
                  flow::node<Address, flow::noop,
                             flow::branch<flow::condition<&copy_address>,
                                          flow::go<Length>, flow::stop>>,
                  flow::node<Length, flow::noop,
                             flow::branch<flow::condition<&copy_length>,
                                          flow::go<Success>, flow::stop>>,
                  flow::node<Success, flow::action<&success>, flow::stop>>>;
};

int install(xv::io::InternetSocket *socket, bool nonblocking)
{
  if (!socket)
  {
    return -1;
  }
  SocketInstallFlow::Context context{socket, nonblocking};
  (void)SocketInstallFlow::Graph::run<0>(context);
  return context.descriptor;
}
bool input_address(unsigned long address, unsigned length, xv::io::InternetEndpoint &endpoint)
{
  sockaddr_in value;
  if (length < sizeof(value) ||
      xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), &value, address, sizeof(value)) < 0 ||
      value.sin_family != AF_INET)
  {
    return false;
  }
  endpoint = {ntohl(value.sin_addr.s_addr), ntohs(value.sin_port)};
  return true;
}
int output_address(unsigned long address, unsigned long length,
                   xv::io::InternetEndpoint endpoint)
{
  if (!address)
  {
    return 0;
  }
  socklen_t capacity;
  auto &memory = xv::routes::process_memory_from_lower();
  sockaddr_in value;
  SocketAddressFlow::Context context{memory,   address,  length,
                                     endpoint, capacity, value};
  (void)SocketAddressFlow::Graph::run<0>(context);
  return context.result;
}
} // namespace
namespace
{
struct SocketBindFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    unsigned long address;
    int length;
    xv::io::InternetEndpoint &local;
    int result = -1;
  };

  static bool copy(Context &c) noexcept
  {
    return input_address(c.address, c.length, c.local);
  }
  static bool permitted(Context &c) noexcept
  {
    return !(c.local.port && c.local.port < 1024 &&
             xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0);
  }
  static void bind(Context &c) noexcept { c.result = xv::routes::net_socket_bind.from_lower(*c.socket, c.local); }
  struct Copy;
  struct Permission;
  struct Bind;
  using Graph = flow::graph<
      Copy, flow::types<flow::node<Copy, flow::noop,
                                   flow::branch<flow::condition<&copy>,
                                                flow::go<Permission>, flow::stop>>,
                        flow::node<Permission, flow::noop,
                                   flow::branch<flow::condition<&permitted>,
                                                flow::go<Bind>, flow::stop>>,
                        flow::node<Bind, flow::action<&bind>, flow::stop>>>;
};
struct SocketConnectFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    xv::fs::File *file;
    unsigned long address;
    int length;
    xv::io::InternetEndpoint &peer;
    int result = -1;
  };

  static bool copy(Context &c) noexcept
  {
    return input_address(c.address, c.length, c.peer);
  }
  static void connect(Context &c) noexcept
  {
    c.result = xv::routes::net_socket_connect.from_lower(*c.socket, c.peer, xv::routes::fs_file_nonblocking.from_lower(*c.file));
  }
  struct Copy;
  struct Connect;
  using Graph =
      flow::graph<Copy,
                  flow::types<flow::node<Copy, flow::noop,
                                         flow::branch<flow::condition<&copy>,
                                                      flow::go<Connect>, flow::stop>>,
                              flow::node<Connect, flow::action<&connect>, flow::stop>>>;
};
struct SocketAcceptFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    xv::fs::File *file;
    unsigned long address, length;
    xv::io::InternetSocket *child = nullptr;
    int error = 0;
    int result = -1;
  };

  static bool accept(Context &c) noexcept
  {
    c.child = xv::routes::net_socket_accept.from_lower(*c.socket, xv::routes::fs_file_nonblocking.from_lower(*c.file), c.error);
    return c.child;
  }
  static void rejected(Context &c) noexcept { c.result = c.error; }
  static bool copy(Context &c) noexcept
  {
    return output_address(c.address, c.length, xv::routes::net_socket_name.from_lower(*c.child, true)) >= 0;
  }
  static void close(Context &c) noexcept { xv::routes::net_socket_close.from_lower(*c.child); }
  static void install(Context &c) noexcept
  {
    c.result = xv::syscall::install(c.child, false);
  }
  struct Accept;
  struct Copy;
  struct Install;
  struct Close;
  struct Rejected;
  using Graph = flow::graph<
      Accept, flow::types<flow::node<Accept, flow::noop,
                                     flow::branch<flow::condition<&accept>,
                                                  flow::go<Copy>, flow::go<Rejected>>>,
                          flow::node<Copy, flow::noop,
                                     flow::branch<flow::condition<&copy>,
                                                  flow::go<Install>, flow::go<Close>>>,
                          flow::node<Install, flow::action<&install>, flow::stop>,
                          flow::node<Close, flow::action<&close>, flow::stop>,
                          flow::node<Rejected, flow::action<&rejected>, flow::stop>>>;
};
struct SocketSendFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    xv::fs::File *file;
    unsigned long data, address;
    int length, flags, address_length;
    xv::io::InternetEndpoint &peer;
    int result = -1;
  };

  static bool addressed(Context &c) noexcept { return c.address != 0; }
  static bool copy(Context &c) noexcept
  {
    return input_address(c.address, c.address_length, c.peer);
  }
  static void send(Context &c) noexcept
  {
    c.result = xv::routes::net_socket_send.from_lower(*c.socket,
        {c.data, xv::routes::fs_file_nonblocking.from_lower(*c.file) || bool(c.flags & MSG_DONTWAIT)}, c.length,
        c.address ? &c.peer : nullptr);
  }
  struct Addressed;
  struct Copy;
  struct Send;
  using Graph = flow::graph<
      Addressed,
      flow::types<
          flow::node<Addressed, flow::noop,
                     flow::branch<flow::condition<&addressed>, flow::go<Copy>,
                                  flow::go<Send>>>,
          flow::node<Copy, flow::noop,
                     flow::branch<flow::condition<&copy>, flow::go<Send>, flow::stop>>,
          flow::node<Send, flow::action<&send>, flow::stop>>>;
};
struct SocketReceiveFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    xv::fs::File *file;
    unsigned long data, address, address_length;
    int length, flags;
    xv::io::InternetEndpoint &peer;
    int result = -1;
  };

  static void receive(Context &c) noexcept
  {
    c.result = xv::routes::net_socket_receive.from_lower(*c.socket,
        {c.data, xv::routes::fs_file_nonblocking.from_lower(*c.file) || bool(c.flags & MSG_DONTWAIT)}, c.length,
        &c.peer);
  }
  static bool received(Context &c) noexcept { return c.result >= 0; }
  static bool copy(Context &c) noexcept
  {
    return output_address(c.address, c.address_length, c.peer) >= 0;
  }
  static void bad_copy(Context &c) noexcept { c.result = -1; }
  struct Receive;
  struct Copy;
  struct BadCopy;
  using Graph = flow::graph<
      Receive, flow::types<flow::node<Receive, flow::action<&receive>,
                                      flow::branch<flow::condition<&received>,
                                                   flow::go<Copy>, flow::stop>>,
                           flow::node<Copy, flow::noop,
                                      flow::branch<flow::condition<&copy>, flow::stop,
                                                   flow::go<BadCopy>>>,
                           flow::node<BadCopy, flow::action<&bad_copy>, flow::stop>>>;
};
struct SocketOptionFlow
{
  struct Context
  {
    xv::io::InternetSocket *socket;
    int level, option;
    unsigned long value, length;
    unsigned &capacity;
    xv::memory::AddressSpace &memory;
    int error = 0, result = -1;
  };

  static bool valid(Context &c) noexcept
  {
    return c.socket && c.level == SOL_SOCKET && c.option == SO_ERROR &&
           xv::routes::vm_copy_in.from_lower(c.memory, &c.capacity, c.length, sizeof(c.capacity)) >= 0 &&
           c.capacity >= sizeof(int);
  }
  static void consume(Context &c) noexcept
  {
    c.error = xv::routes::net_socket_error.from_lower(*c.socket);
    c.capacity = sizeof(c.error);
  }
  static bool copy_value(Context &c) noexcept
  {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.value, &c.error, sizeof(c.error)) >= 0;
  }
  static bool copy_length(Context &c) noexcept
  {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.length, &c.capacity, sizeof(c.capacity)) >= 0;
  }
  static void success(Context &c) noexcept { c.result = 0; }
  struct Validate;
  struct Consume;
  struct Value;
  struct Length;
  struct Success;
  using Graph = flow::graph<
      Validate,
      flow::types<flow::node<Validate, flow::noop,
                             flow::branch<flow::condition<&valid>, flow::go<Consume>,
                                          flow::stop>>,
                  flow::node<Consume, flow::action<&consume>, flow::go<Value>>,
                  flow::node<Value, flow::noop,
                             flow::branch<flow::condition<&copy_value>,
                                          flow::go<Length>, flow::stop>>,
                  flow::node<Length, flow::noop,
                             flow::branch<flow::condition<&copy_length>,
                                          flow::go<Success>, flow::stop>>,
                  flow::node<Success, flow::action<&success>, flow::stop>>>;
};

} // namespace

unsigned long sys_socket()
{
  int domain, type, protocol;
  argument_integer(0, &domain);
  argument_integer(1, &type);
  argument_integer(2, &protocol);
  if (domain == AF_UNIX)
  {
    unsigned options = type & (SOCK_NONBLOCK | SOCK_CLOEXEC);
    type &= ~(SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (protocol || (type != SOCK_STREAM && type != SOCK_SEQPACKET))
    { return -EOPNOTSUPP; }
    auto *object = xv::routes::ipc_local_socket.from_lower(type);
    return object ? install_local(object, options) : -ENOMEM;
  }
  if (domain != AF_INET || (type & ~(SOCK_NONBLOCK | 3)))
  {
    return -1;
  }
  return install(xv::routes::net_create_socket.from_lower(type & ~SOCK_NONBLOCK, protocol),
                 type & SOCK_NONBLOCK);
}
unsigned long sys_sockbind()
{
  auto *socket = socket_argument();
  unsigned long address;
  int length;
  argument_address(1, &address);
  argument_integer(2, &length);
  if (auto *local = local_argument())
  {
    sockaddr_un value;
    int error = unix_path(address, length, value);
    return error ? error : xv::routes::ipc_local_bind_path.from_lower(*local, value.sun_path);
  }
  xv::io::InternetEndpoint local;
  if (!socket || length < 0)
  {
    return !socket ? socket_argument_error() : -EINVAL;
  }
  SocketBindFlow::Context context{socket, address, length, local};
  (void)SocketBindFlow::Graph::run<0>(context);
  return context.result;
}
unsigned long sys_connect()
{
  xv::fs::File *file;
  auto *socket = socket_argument(&file);
  unsigned long address;
  int length;
  argument_address(1, &address);
  argument_integer(2, &length);
  if (auto *local = local_argument())
  {
    sockaddr_un value;
    int error = unix_path(address, length, value);
    return error ? error : xv::routes::ipc_local_connect_path.from_lower(*local, value.sun_path, xv::routes::fs_file_nonblocking.from_lower(*file));
  }
  xv::io::InternetEndpoint peer;
  if (!socket || length < 0)
  {
    return !socket ? socket_argument_error() : -EINVAL;
  }
  SocketConnectFlow::Context context{socket, file, address, length, peer};
  (void)SocketConnectFlow::Graph::run<0>(context);
  return context.result;
}
unsigned long sys_listen()
{
  auto *socket = socket_argument();
  int backlog;
  argument_integer(1, &backlog);
  if (auto *local = local_argument()) { return xv::routes::ipc_local_listen.from_lower(*local, backlog); }
  return socket ? xv::routes::net_socket_listen.from_lower(*socket, backlog) : socket_argument_error();
}
unsigned long sys_accept()
{
  xv::fs::File *file;
  auto *socket = socket_argument(&file);
  unsigned long address, length;
  argument_address(1, &address);
  argument_address(2, &length);
  if (auto *local = local_argument())
  {
    if (address && !length) { return -EFAULT; }
    int error = 0;
    auto *child = xv::routes::ipc_local_accept.from_lower(*local, xv::routes::fs_file_nonblocking.from_lower(*file), error);
    if (!child) { return error; }
    if (address)
    {
      error = unix_name(address, length, *xv::routes::ipc_query_local_socket.from_lower(child), true);
      if (error) { xv::routes::ipc_close_endpoint.from_lower(*child); return error; }
    }
    return install_local(child, 0);
  }
  if (!socket)
  {
    return socket_argument_error();
  }
  SocketAcceptFlow::Context context{socket, file, address, length};
  (void)SocketAcceptFlow::Graph::run<0>(context);
  return context.result;
}
unsigned long sys_sendto()
{
  xv::fs::File *file;
  auto *socket = socket_argument(&file);
  unsigned long data, address;
  int length, flags, address_length;
  argument_address(1, &data);
  argument_integer(2, &length);
  argument_integer(3, &flags);
  argument_address(4, &address);
  argument_integer(5, &address_length);
  if (auto *local = socket ? nullptr : local_argument())
  {
    if (length < 0)
    {
      return -EINVAL;
    }
    if (address || address_length)
    {
      return -EISCONN;
    }
    if (xv::routes::fs_file_nonblocking.from_lower(*file))
    {
      flags |= MSG_DONTWAIT;
    }
    iovec vector{reinterpret_cast<void *>(data), unsigned(length)};
    return xv::routes::ipc_local_send.from_lower(*local, &vector, 1, true, flags, {}, 0);
  }
  if (!socket || length < 0 || (flags & ~MSG_DONTWAIT) || address_length < 0)
  {
    return !socket ? socket_argument_error() : -EINVAL;
  }
  xv::io::InternetEndpoint peer;
  SocketSendFlow::Context context{socket, file,  data,           address,
                                  length, flags, address_length, peer};
  (void)SocketSendFlow::Graph::run<0>(context);
  return context.result;
}
unsigned long sys_recvfrom()
{
  xv::fs::File *file;
  auto *socket = socket_argument(&file);
  unsigned long data, address, address_length;
  int length, flags;
  argument_address(1, &data);
  argument_integer(2, &length);
  argument_integer(3, &flags);
  argument_address(4, &address);
  argument_address(5, &address_length);
  if (auto *local = socket ? nullptr : local_argument())
  {
    if (length < 0)
    {
      return -EINVAL;
    }
    if (xv::routes::fs_file_nonblocking.from_lower(*file))
    {
      flags |= MSG_DONTWAIT;
    }
    iovec vector{reinterpret_cast<void *>(data), unsigned(length)};
    xv::ipc::Rights discarded;
    unsigned output_flags = 0;
    int result = xv::routes::ipc_local_receive.from_lower(*local, &vector, 1, true, flags, discarded, output_flags, 0);
    xv::routes::ipc_release_rights.from_lower(discarded);
    if (result >= 0 && address && unix_name(address, address_length, *local, true) < 0)
    {
      return -EFAULT;
    }
    return result;
  }
  if (!socket || length < 0 || (flags & ~MSG_DONTWAIT))
  {
    return !socket ? socket_argument_error() : -EINVAL;
  }
  xv::io::InternetEndpoint peer;
  SocketReceiveFlow::Context context{socket,         file,   data,  address,
                                     address_length, length, flags, peer};
  (void)SocketReceiveFlow::Graph::run<0>(context);
  return context.result;
}
unsigned long sys_shutdown()
{
  auto *socket = socket_argument();
  int how;
  argument_integer(1, &how);
  if (auto *local = local_argument())
  {
    return xv::routes::ipc_local_shutdown.from_lower(*local, how);
  }
  return socket ? xv::routes::net_socket_shutdown.from_lower(*socket, how) : socket_argument_error();
}
unsigned long sys_getsockname()
{
  auto *socket = socket_argument();
  unsigned long address, length;
  argument_address(1, &address);
  argument_address(2, &length);
  if (auto *local = local_argument())
  {
    return unix_name(address, length, *local, false);
  }
  return !socket ? socket_argument_error()
         : !address ? -EFAULT : output_address(address, length, xv::routes::net_socket_name.from_lower(*socket, false));
}
unsigned long sys_getpeername()
{
  auto *socket = socket_argument();
  unsigned long address, length;
  argument_address(1, &address);
  argument_address(2, &length);
  if (auto *local = local_argument())
  {
    return unix_name(address, length, *local, true);
  }
  if (!socket || !address)
  {
    return !socket ? socket_argument_error() : -EFAULT;
  }
  auto peer = xv::routes::net_socket_name.from_lower(*socket, true);
  return peer.port ? output_address(address, length, peer) : -ENOTCONN;
}
unsigned long sys_getsockopt()
{
  auto *socket = socket_argument();
  int level, option;
  unsigned long value, length;
  argument_integer(1, &level);
  argument_integer(2, &option);
  argument_address(3, &value);
  argument_address(4, &length);
  unsigned capacity;
  auto &memory = xv::routes::process_memory_from_lower();
  if (auto *local = local_argument())
  {
    if (level != SOL_SOCKET || (option != SO_ERROR && option != SO_TYPE))
    { return -EOPNOTSUPP; }
    if (xv::routes::vm_copy_in.from_lower(memory, &capacity, length, sizeof(capacity)) < 0) { return -EFAULT; }
    int result = option == SO_TYPE ? xv::routes::ipc_local_type.from_lower(*local) : 0;
    socklen_t actual = sizeof(result);
    if (capacity > actual) { capacity = actual; }
    return xv::routes::vm_copy_out.from_lower(memory, value, &result, capacity) < 0 ||
           xv::routes::vm_copy_out.from_lower(memory, length, &actual, sizeof(actual)) < 0 ? -EFAULT : 0;
  }
  if (!socket) { return socket_argument_error(); }
  SocketOptionFlow::Context context{socket, level,    option, value,
                                    length, capacity, memory};
  (void)SocketOptionFlow::Graph::run<0>(context);
  return context.result;
}

unsigned long sys_setsockopt()
{
  auto *socket = socket_argument();
  if (!socket)
    return local_argument() ? -EOPNOTSUPP : socket_argument_error();

  int level, option, size;
  unsigned long value;
  argument_integer(1, &level);
  argument_integer(2, &option);
  argument_address(3, &value);
  argument_integer(4, &size);
  if (level != SOL_SOCKET || option != SO_RCVTIMEO)
    return -EOPNOTSUPP;
  if (size != sizeof(timeval))
    return -EINVAL;
  timeval timeout;
  if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(),
                                       &timeout, value, sizeof(timeout)) < 0)
    return -EFAULT;
  if (timeout.tv_sec < 0 || timeout.tv_sec > 2147483 ||
      timeout.tv_usec < 0 || timeout.tv_usec >= 1000000)
    return -EINVAL;
  const unsigned long milliseconds = timeout.tv_sec * 1000 + (timeout.tv_usec + 999) / 1000;
  return xv::routes::net_socket_receive_timeout.from_lower(*socket, milliseconds);
}

XV_BOOT_SYSCALL(socket)
XV_BOOT_SYSCALL(sockbind)
XV_BOOT_SYSCALL(connect, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(listen)
XV_BOOT_SYSCALL(accept, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(sendto, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(recvfrom, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(shutdown)
XV_BOOT_SYSCALL(getsockname)
XV_BOOT_SYSCALL(getpeername)
XV_BOOT_SYSCALL(getsockopt)
XV_BOOT_SYSCALL(setsockopt)
} // namespace xv::syscall
