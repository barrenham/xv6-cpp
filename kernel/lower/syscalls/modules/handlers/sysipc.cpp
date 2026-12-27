module;
#include "kernel/io/ipc_types.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/services/network/boundary/abi/socket.h"
#include "kernel/io/posix_errno.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/io/mman.h"
#include "kernel/core/arch/riscv/register_constants.h"
export module xv.syscall.ipc;
import xv.memory_routes;
import xv.kernel_services;
import xv.object_routes;
import xv.syscall.arguments;
import xv.io;
import xv.runtime;

namespace xv::syscall
{
namespace
{
xv::fs::File *
file_argument() {
  int descriptor;
  argument_integer(0, &descriptor);
  return xv::routes::process_pin_current_file.from_lower(descriptor);
}

int
vectors(unsigned long address, msghdr &message, iovec *iov) {
  auto &memory = xv::routes::process_memory_from_lower();
  if (xv::routes::vm_copy_in.from_lower(memory, &message, address, sizeof(message)) < 0)
  {
    return -EFAULT;
  }
  if (message.msg_iovlen < 0 || message.msg_iovlen > int(xv::ipc::MaxVectors))
  {
    return -EMSGSIZE;
  }
  if (message.msg_iovlen &&
      xv::routes::vm_copy_in.from_lower(memory, iov, reinterpret_cast<unsigned long>(message.msg_iov),
                     message.msg_iovlen * sizeof(iovec)) < 0)
  {
    return -EFAULT;
  }
  return 0;
}
} // namespace

unsigned long
sys_socketpair() {
  int domain, type, protocol;
  unsigned long address;
  argument_integer(0, &domain);
  argument_integer(1, &type);
  argument_integer(2, &protocol);
  argument_address(3, &address);
  if (domain != AF_UNIX)
  {
    return -EAFNOSUPPORT;
  }
  unsigned options = type & (SOCK_NONBLOCK | SOCK_CLOEXEC);
  type &= ~(SOCK_NONBLOCK | SOCK_CLOEXEC);
  if (protocol || (type != SOCK_STREAM && type != SOCK_DGRAM && type != SOCK_SEQPACKET))
  {
    return -EOPNOTSUPP;
  }
  xv::io::IoObject *objects[2]{};
  if (!xv::routes::ipc_socket_pair.from_lower(type, objects))
  {
    return -ENOMEM;
  }
  xv::fs::File *files[2]{};
  int descriptors[2]{-1, -1};
  unsigned long generations[2]{};
  int error = -ENFILE;
  for (unsigned i = 0; i < 2; ++i)
  {
    files[i] = xv::routes::fs_file_allocate.from_lower();
    if (!files[i])
    {
      break;
    }
    xv::routes::fs_file_bind_ipc_object.from_lower(*files[i], *objects[i], options & SOCK_NONBLOCK, true, true);
    xv::routes::ipc_local_attach_file.from_lower(*xv::routes::ipc_query_local_socket.from_lower(objects[i]), files[i]);
    descriptors[i] = xv::routes::install_current_fd_from_lower(
        files[i], options & SOCK_CLOEXEC ? FD_CLOEXEC : 0, 0, &generations[i]);
    if (descriptors[i] < 0)
    {
      error = -EMFILE;
      break;
    }
  }
  bool success = descriptors[0] >= 0 && descriptors[1] >= 0;
  if (success && xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), address, descriptors,
                                                           sizeof(descriptors)) < 0)
  {
    success = false;
    error = -EFAULT;
  }
  if (!success)
  {
    for (unsigned i = 0; i < 2; ++i)
    {
      if (descriptors[i] >= 0)
      {
        xv::routes::close_current_fd_from_lower(descriptors[i], generations[i]);
      }
      else if (files[i])
      {
        xv::routes::fs_file_release.from_lower(files[i]);
      }
      else
      {
        xv::routes::ipc_close_endpoint.from_lower(*objects[i]);
      }
    }
  }
  return success ? 0 : error;
}

unsigned long
sys_sendmsg() {
  auto *file = file_argument();
  if (!file)
  {
    return -EBADF;
  }
  auto *socket = xv::routes::ipc_query_local_socket.from_lower(xv::routes::fs_file_object.from_lower(file));
  if (!socket)
  {
    return xv::routes::fs_file_network_socket.from_lower(file)
               ? -EOPNOTSUPP
               : -ENOTSOCK;
  }
  unsigned long address;
  int flags;
  argument_address(1, &address);
  argument_integer(2, &flags);
  msghdr message;
  iovec iov[xv::ipc::MaxVectors];
  int error = vectors(address, message, iov);
  if (error < 0)
  {
    return error;
  }
  if (message.msg_name && message.msg_namelen)
  {
    return -EISCONN;
  }
  alignas(unsigned long) unsigned char
      control[CMSG_SPACE(xv::ipc::MaxRights * sizeof(int))]{};
  if (message.msg_controllen > sizeof(control))
  {
    return -EMSGSIZE;
  }
  xv::ipc::Rights rights;
  if (message.msg_controllen)
  {
    if (xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), control, reinterpret_cast<unsigned long>(message.msg_control),
            message.msg_controllen) < 0)
    {
      return -EFAULT;
    }
    unsigned at = 0;
    while (at < message.msg_controllen)
    {
      if (message.msg_controllen - at < sizeof(cmsghdr))
      {
        return -EINVAL;
      }
      auto &header = *reinterpret_cast<const cmsghdr *>(control + at);
      if (header.cmsg_len < CMSG_LEN(0) ||
          header.cmsg_len > message.msg_controllen - at ||
          header.cmsg_level != SOL_SOCKET || header.cmsg_type != SCM_RIGHTS ||
          (header.cmsg_len - CMSG_LEN(0)) % sizeof(int))
      {
        return -EINVAL;
      }
      unsigned count = (header.cmsg_len - CMSG_LEN(0)) / sizeof(int);
      if (count > xv::ipc::MaxRights - rights.count)
      {
        return -EMSGSIZE;
      }
      auto *descriptors = reinterpret_cast<const int *>(CMSG_DATA(&header));
      for (unsigned i = 0; i < count; ++i)
      {
        auto *passed = xv::routes::process_pin_current_file.from_lower(descriptors[i]);
        if (!passed)
        {
          return -EBADF;
        }
        rights.files[rights.count++] = passed;
      }
      unsigned next = CMSG_ALIGN(header.cmsg_len);
      if (next > message.msg_controllen - at)
      {
        break;
      }
      at += next;
    }
  }
  if (xv::routes::fs_file_nonblocking.from_lower(*file))
  {
    flags |= MSG_DONTWAIT;
  }
  return xv::routes::ipc_local_send.from_lower(*socket, iov, message.msg_iovlen, true, flags, rights, 0);
}

unsigned long
sys_recvmsg() {
  auto *file = file_argument();
  if (!file)
  {
    return -EBADF;
  }
  auto *socket = xv::routes::ipc_query_local_socket.from_lower(xv::routes::fs_file_object.from_lower(file));
  if (!socket)
  {
    return xv::routes::fs_file_network_socket.from_lower(file)
               ? -EOPNOTSUPP
               : -ENOTSOCK;
  }
  unsigned long address;
  int flags;
  argument_address(1, &address);
  argument_integer(2, &flags);
  msghdr message;
  iovec iov[xv::ipc::MaxVectors];
  int error = vectors(address, message, iov);
  if (error < 0)
  {
    return error;
  }
  if (xv::routes::fs_file_nonblocking.from_lower(*file))
  {
    flags |= MSG_DONTWAIT;
  }
  xv::ipc::Rights rights;
  unsigned output_flags = 0;
  int result =
      xv::routes::ipc_local_receive.from_lower(*socket, iov, message.msg_iovlen, true, flags, rights, output_flags, 0);
  if (result < 0)
  {
    xv::routes::ipc_release_rights.from_lower(rights);
    return result;
  }
  alignas(unsigned long) unsigned char
      control[CMSG_SPACE(xv::ipc::MaxRights * sizeof(int))]{};
  unsigned capacity = message.msg_controllen;
  unsigned fit =
      capacity >= CMSG_LEN(sizeof(int)) ? (capacity - CMSG_LEN(0)) / sizeof(int) : 0;
  if (fit > rights.count)
  {
    fit = rights.count;
  }
  int installed[xv::ipc::MaxRights]{};
  unsigned long generations[xv::ipc::MaxRights]{};
  unsigned count = 0;
  for (; count < fit; ++count)
  {
    auto *owned = static_cast<xv::fs::File *>(rights.files[count]);
    installed[count] = xv::routes::install_current_fd_from_lower(
        owned, flags & MSG_CMSG_CLOEXEC ? FD_CLOEXEC : 0, 0, &generations[count]);
    if (installed[count] < 0)
    {
      break;
    }
    rights.files[count] = nullptr;
  }
  if (count < rights.count)
  {
    output_flags |= MSG_CTRUNC;
  }
  message.msg_flags = output_flags;
  message.msg_namelen = 0;
  message.msg_controllen = count ? CMSG_LEN(count * sizeof(int)) : 0;
  if (count)
  {
    auto &header = *reinterpret_cast<cmsghdr *>(control);
    header.cmsg_len = message.msg_controllen;
    header.cmsg_level = SOL_SOCKET;
    header.cmsg_type = SCM_RIGHTS;
    xv::runtime::move(CMSG_DATA(&header), installed, count * sizeof(int));
    if (xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), reinterpret_cast<unsigned long>(message.msg_control), control,
            message.msg_controllen) < 0)
    {
      error = -EFAULT;
    }
  }
  if (!error &&
      xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), address, &message, sizeof(message)) < 0)
  {
    error = -EFAULT;
  }
  for (unsigned i = 0; i < rights.count; ++i)
  {
    if (rights.files[i])
    {
      xv::routes::fs_file_release.from_lower(static_cast<xv::fs::File *>(rights.files[i]));
    }
  }
  if (error)
  {
    for (unsigned i = 0; i < count; ++i)
    {
      xv::routes::close_current_fd_from_lower(installed[i], generations[i]);
    }
    return error;
  }
  return result;
}
} // namespace xv::syscall

namespace xv::syscall
{
namespace
{
int
shared_name(unsigned long address, char name[256]) {
  for (unsigned i = 0; i < 256; ++i)
  {
    if (address + i < address ||
        xv::routes::vm_copy_in.from_lower(xv::routes::process_memory_from_lower(), name + i, address + i, 1) < 0)
    {
      return -EFAULT;
    }
    if (!name[i])
    {
      return 0;
    }
  }
  return -ENAMETOOLONG;
}
} // namespace

unsigned long
sys_shm_open() {
  unsigned long address;
  int flags, mode;
  argument_address(0, &address);
  argument_integer(1, &flags);
  argument_integer(2, &mode);
  char name[256];
  int error = shared_name(address, name);
  if (error)
  {
    return error;
  }
  auto *object = xv::routes::ipc_shared_open.from_lower(name, flags, mode, error);
  if (!object)
  {
    return error;
  }
  auto *file = xv::routes::fs_file_allocate.from_lower();
  if (!file)
  {
    xv::routes::ipc_close_endpoint.from_lower(*object);
    return -ENFILE;
  }
  xv::routes::fs_file_bind_ipc_object.from_lower(*file, *object, false, true,
                              (flags & O_ACCMODE) == O_RDWR);
  int descriptor = xv::routes::install_current_fd_from_lower(file, FD_CLOEXEC);
  if (descriptor < 0)
  {
    xv::routes::fs_file_release.from_lower(file);
    return -EMFILE;
  }
  return descriptor;
}

unsigned long
sys_shm_unlink() {
  unsigned long address;
  argument_address(0, &address);
  char name[256];
  int error = shared_name(address, name);
  return error ? error : xv::routes::ipc_shared_unlink.from_lower(name);
}

unsigned long
sys_mmap() {
  unsigned long hint, bytes, offset;
  int protection, flags, descriptor;
  argument_address(0, &hint);
  argument_address(1, &bytes);
  argument_integer(2, &protection);
  argument_integer(3, &flags);
  argument_integer(4, &descriptor);
  argument_address(5, &offset);
  if (!bytes || bytes > 256UL * 4096 || offset % 4096 ||
      (protection & ~(PROT_READ | PROT_WRITE | PROT_EXEC)) ||
      (flags & ~(MAP_SHARED | MAP_PRIVATE | MAP_ANONYMOUS)) ||
      ((flags & (MAP_SHARED | MAP_PRIVATE)) != MAP_SHARED &&
       (flags & (MAP_SHARED | MAP_PRIVATE)) != MAP_PRIVATE))
  {
    return -EINVAL;
  }
  unsigned count = (bytes + 4095) / 4096;
  unsigned permissions =
      protection ? PTE_U | ((protection & (PROT_READ | PROT_WRITE)) ? PTE_R : 0) |
                       ((protection & PROT_WRITE) ? PTE_W : 0) |
                       ((protection & PROT_EXEC) ? PTE_X : 0)
                 : 0;
  if (flags & MAP_ANONYMOUS)
  {
    if (offset)
    {
      return -EINVAL;
    }
    const auto result = xv::routes::vm_map_anonymous.from_lower(
        xv::routes::process_memory_from_lower(), count, permissions, flags & MAP_PRIVATE, hint);
    return result ? result : static_cast<unsigned long>(-ENOMEM);
  }
  auto *file = xv::routes::process_pin_current_file.from_lower(descriptor);
  if (!file)
  {
    return -EBADF;
  }
  auto *object = xv::routes::ipc_query_shared_memory.from_lower(xv::routes::fs_file_object.from_lower(file));
  if (!object)
  {
    if (offset > 0xffffffffUL)
    {
      return -EINVAL;
    }
    xv::fs::FileMapping *backing = nullptr;
    unsigned maximum = 0;
    int error = xv::routes::fs_file_map_file.from_lower(file, offset, count, flags & MAP_SHARED,
                                         protection & PROT_WRITE, backing, maximum);
    if (error)
    {
      return error;
    }
    unsigned maximum_permissions =
        PTE_U | PTE_R | PTE_X | ((maximum & PROT_WRITE) ? PTE_W : 0);
    auto address = xv::routes::vm_map_shared_pages.from_lower(xv::routes::process_memory_from_lower(), nullptr, count, permissions, flags & MAP_PRIVATE, hint, maximum_permissions,
        xv::routes::fs_mapping_backing.from_lower(*backing));
    xv::routes::fs_mapping_release.from_lower(*backing);
    return address ? address : static_cast<unsigned long>(-ENOMEM);
  }
  if ((protection & PROT_EXEC) ||
      ((flags & MAP_SHARED) && (protection & PROT_WRITE) && !xv::routes::ipc_shared_writable.from_lower(*object)))
  {
    return -EACCES;
  }
  if (offset / 4096 > 256 || count > 256 - offset / 4096)
  {
    return -EINVAL;
  }
  auto *backing = xv::routes::ipc_shared_mapping.from_lower(*object, offset / 4096);
  if (!backing)
  {
    return -ENOMEM;
  }
  auto result = xv::routes::vm_map_shared_pages.from_lower(xv::routes::process_memory_from_lower(), nullptr, count, permissions, flags & MAP_PRIVATE, hint,
      PTE_U | PTE_R | ((xv::routes::ipc_shared_writable.from_lower(*object) || (flags & MAP_PRIVATE)) ? PTE_W : 0),
      backing);
  backing->release();
  return result ? result : static_cast<unsigned long>(-ENOMEM);
}

unsigned long
sys_msync() {
  unsigned long address, bytes;
  int flags;
  argument_address(0, &address);
  argument_address(1, &bytes);
  argument_integer(2, &flags);
  if ((flags & ~(MS_SYNC | MS_ASYNC | MS_INVALIDATE)) ||
      ((flags & (MS_SYNC | MS_ASYNC)) != MS_SYNC &&
       (flags & (MS_SYNC | MS_ASYNC)) != MS_ASYNC))
  {
    return -EINVAL;
  }
  if (flags & MS_ASYNC)
  {
    return -EOPNOTSUPP;
  }
  return xv::routes::vm_sync_mappings.from_lower(xv::routes::process_memory_from_lower(), address, bytes);
}

unsigned long
sys_mprotect() {
  unsigned long address, bytes;
  int protection;
  argument_address(0, &address);
  argument_address(1, &bytes);
  argument_integer(2, &protection);
  if (protection & ~(PROT_READ | PROT_WRITE | PROT_EXEC))
  {
    return -EINVAL;
  }
  unsigned permissions =
      protection ? PTE_U | ((protection & (PROT_READ | PROT_WRITE)) ? PTE_R : 0) |
                       ((protection & PROT_WRITE) ? PTE_W : 0) |
                       ((protection & PROT_EXEC) ? PTE_X : 0)
                 : 0;
  return xv::routes::vm_protect_mappings.from_lower(xv::routes::process_memory_from_lower(), address, bytes, permissions);
}

unsigned long
sys_munmap() {
  unsigned long address, length;
  argument_address(0, &address);
  argument_address(1, &length);
  return xv::routes::vm_unmap_shared_pages.from_lower(xv::routes::process_memory_from_lower(), address, length);
}

XV_BOOT_SYSCALL(mmap)
XV_BOOT_SYSCALL(mprotect)
XV_BOOT_SYSCALL(msync)
XV_BOOT_SYSCALL(munmap)
XV_BOOT_SYSCALL(shm_open)
XV_BOOT_SYSCALL(shm_unlink)
XV_BOOT_SYSCALL(socketpair)
XV_BOOT_SYSCALL(sendmsg, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(recvmsg, RestartOnStop | RestartOnSignal)
} // namespace xv::syscall
