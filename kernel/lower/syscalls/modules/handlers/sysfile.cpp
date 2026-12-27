module;
#include "kernel/io/filesystem_types.h"
#include "kernel/io/driver_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/lower/syscalls/boundary/boot_plugin.h"
#include "kernel/core/support/flow.h"

//
// File-system system calls.
// Mostly argument checking, since we don't trust
// user code, and calls into file.c and fs.c.
//

#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/legacy_dirent.h"
#include "kernel/services/filesystem/boundary/abi/mount.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "kernel/core/support/param.h"
#include "kernel/core/support/types.h"

export module xv.syscall.files;
import xv.vm_types;
import xv.memory_routes;
import xv.kernel_services;

import xv.runtime;

import xv.syscall.arguments;
import xv.sync;
import xv.routes;
import xv.lower_messages;
import xv.device_routes;
import xv.print;

namespace xv::syscall
{

uint64
sys_kmod() {
  int operation;
  unsigned long argument, value;
  argument_integer(0, &operation);
  argument_address(1, &argument);
  argument_address(2, &value);
  return xv::lower_messages::driver_control.publish(operation, argument, value);
}

// Fetch the nth word-sized system call argument as a file descriptor
// and return both the descriptor and the corresponding xv::fs::File.
static int
argfd(int n, int *pfd, xv::fs::File **pf) {
  int fd;
  xv::fs::File *f;

  argument_integer(n, &fd);
  if (fd < 0 || fd >= NOFILE || (f = xv::routes::process_pin_current_file.from_lower(fd)) == 0)
  {
    return -1;
  }
  if (pfd)
  {
    *pfd = fd;
  }
  if (pf)
  {
    *pf = f;
  }
  return 0;
}

// Allocate a file descriptor for the given file.
// Takes over file reference from caller on success.
static int
fdalloc(xv::fs::File *f) {
  return xv::routes::install_current_fd_from_lower(f);
}

uint64
sys_dup(void) {
  int descriptor;
  argument_integer(0, &descriptor);
  return xv::routes::fs_duplicate_fd.from_lower(xv::routes::process_file_context.from_lower(), descriptor);
}

uint64
sys_read(void) {
  xv::fs::File *f;
  int n;
  uint64 p;

  argument_address(1, &p);
  argument_integer(2, &n);
  if (argfd(0, 0, &f) < 0)
  {
    return -EBADF;
  }
  if (n > 0 && !xv::routes::vm_prefault_mappings.from_lower(xv::routes::process_memory_from_lower(), p, n, xv::memory::FaultAccess::Write))
  {
    return -EFAULT;
  }
  return xv::routes::fs_file_read.from_lower(f, p, n);
}

uint64
sys_write(void) {
  xv::fs::File *f;
  int n;
  uint64 p;

  argument_address(1, &p);
  argument_integer(2, &n);
  if (argfd(0, 0, &f) < 0)
  {
    return -EBADF;
  }

  if (n > 0 && !xv::routes::vm_prefault_mappings.from_lower(xv::routes::process_memory_from_lower(), p, n, xv::memory::FaultAccess::Read))
  {
    return -EFAULT;
  }
  return xv::routes::fs_file_write.from_lower(f, p, n);
}

uint64
sys_close(void) {
  int descriptor;
  argument_integer(0, &descriptor);
  return xv::routes::close_current_fd_from_lower(descriptor) ? 0 : -EBADF;
}

uint64
sys_getdents64() {
  xv::fs::File *file;
  unsigned long destination;
  int count;
  if (argfd(0, nullptr, &file) < 0)
  {
    return -1;
  }
  argument_address(1, &destination);
  argument_integer(2, &count);
  if (count > 0 && !xv::routes::vm_prefault_mappings.from_lower(xv::routes::process_memory_from_lower(), destination, count, xv::memory::FaultAccess::Write))
  {
    return -EFAULT;
  }
  return xv::routes::fs_file_getdents64.from_lower(file, destination, count);
}

uint64
sys_fstat(void) {
  xv::fs::File *f;
  uint64 st; // user pointer to struct stat

  argument_address(1, &st);
  if (argfd(0, 0, &f) < 0)
  {
    return -1;
  }
  if (!xv::routes::vm_prefault_mappings.from_lower(xv::routes::process_memory_from_lower(), st, sizeof(struct stat), xv::memory::FaultAccess::Write))
  {
    return -EFAULT;
  }
  return xv::routes::fs_file_stat.from_lower(f, st);
}

uint64
sys_link(void) {
  char old[MAXPATH], next[MAXPATH];
  if (argument_string(0, old, MAXPATH) < 0 || argument_string(1, next, MAXPATH) < 0)
  {
    return -1;
  }
  return xv::routes::fs_vfs_link.from_lower(old, next);
}

uint64
sys_unlink(void) {
  char path[MAXPATH];
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  return xv::routes::fs_vfs_unlink.from_lower(path);
}

namespace
{
namespace flow = xv::flow;

struct OpenFlow
{
  struct Context
  {
    char *path;
    int mode;
    xv::fs::Inode *inode = nullptr;
    xv::fs::File *file = nullptr;
    int descriptor = -1;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  creating(Context &c) noexcept {
    return c.mode & O_CREATE;
  }

  static bool
  create(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_create.from_lower(c.path, T_FILE, 0, 0, !(c.mode & O_NOFOLLOW));
    return c.inode;
  }

  static bool
  lookup(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_lookup.from_lower(c.path, false, !(c.mode & O_NOFOLLOW));
    return c.inode;
  }

  static void
  lock(Context &c) noexcept {
    xv::routes::fs_vfs_lock.from_lower(c.inode);
  }

  static bool
  existing_kind(Context &c) noexcept {
    return xv::routes::fs_inode_kind.from_lower(*c.inode) != T_SYMLINK && xv::routes::fs_inode_kind.from_lower(*c.inode) != T_SOCKET &&
           (xv::routes::fs_inode_kind.from_lower(*c.inode) != T_DIR ||
            (c.mode & ~(O_NONBLOCK | O_CLOEXEC)) == O_RDONLY);
  }

  static bool
  permitted(Context &c) noexcept {
    unsigned access = (c.mode & O_ACCMODE) == O_WRONLY ? 2
                      : (c.mode & O_ACCMODE) == O_RDWR ? 6
                                                       : 4;
    return (c.mode & O_ACCMODE) != 3 &&
           xv::routes::fs_vfs_allowed.from_lower(
               c.inode,
               access | ((c.mode & O_TRUNC) && xv::routes::fs_inode_kind.from_lower(*c.inode) == T_FILE ? 2 : 0), false);
  }

  static bool
  writable_mount(Context &c) noexcept {
    return !(xv::routes::fs_inode_kind.from_lower(*c.inode) == T_FILE && xv::routes::fs_inode_read_only.from_lower(*c.inode) &&
             ((c.mode & O_ACCMODE) != O_RDONLY || (c.mode & O_TRUNC)));
  }

  static bool
  allocate(Context &c) noexcept {
    c.file = xv::routes::fs_file_allocate.from_lower();
    return c.file;
  }

  static bool
  install(Context &c) noexcept {
    xv::routes::fs_vfs_unlock.from_lower(c.inode);
    c.descriptor = xv::routes::install_current_fd_from_lower(
        c.file, c.mode & O_CLOEXEC ? FD_CLOEXEC : 0);
    return c.descriptor >= 0;
  }

  static bool
  bind(Context &c) noexcept {
    return xv::routes::fs_file_bind_inode.from_lower(*c.file, *c.inode, !(c.mode & O_WRONLY),
                                      (c.mode & O_WRONLY) || (c.mode & O_RDWR),
                                      c.mode & O_NONBLOCK, c.mode & O_APPEND);
  }

  static bool
  truncating(Context &c) noexcept {
    return (c.mode & O_TRUNC) && xv::routes::fs_inode_kind.from_lower(*c.inode) == T_FILE;
  }

  static bool
  truncate(Context &c) noexcept {
    return xv::routes::fs_inode_truncate_for_open.from_lower(*c.inode);
  }

  static void
  unlock_bound(Context &c) noexcept {
    xv::routes::fs_vfs_unlock.from_lower(c.inode);
  }

  static void
  release_file(Context &c) noexcept {
    xv::routes::fs_file_release.from_lower(c.file);
  }

  static void
  release_inode(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.inode);
  }

  static void
  success(Context &c) noexcept {
    c.result = c.descriptor;
  }
  struct Choose;
  struct Create;
  struct Lookup;
  struct Lock;
  struct Permission;
  struct Mount;
  struct Allocate;
  struct Install;
  struct Bind;
  struct Truncating;
  struct Truncate;
  struct UnlockBound;
  struct ReleaseBound;
  struct Success;
  struct ReleaseFile;
  struct ReleaseInode;
  using Graph = flow::graph<
      Choose,
      flow::types<
          flow::node<Choose, flow::noop,
                     flow::branch<flow::condition<&creating>, flow::go<Create>,
                                  flow::go<Lookup>>>,
          flow::node<
              Create, flow::noop,
              flow::branch<flow::condition<&create>, flow::go<Permission>, flow::stop>>,
          flow::node<
              Lookup, flow::noop,
              flow::branch<flow::condition<&lookup>, flow::go<Lock>, flow::stop>>,
          flow::node<Lock, flow::action<&lock>,
                     flow::branch<flow::condition<&existing_kind>, flow::go<Permission>,
                                  flow::go<ReleaseInode>>>,
          flow::node<Permission, flow::noop,
                     flow::branch<flow::condition<&permitted>, flow::go<Mount>,
                                  flow::go<ReleaseInode>>>,
          flow::node<Mount, flow::noop,
                     flow::branch<flow::condition<&writable_mount>, flow::go<Allocate>,
                                  flow::go<ReleaseInode>>>,
          flow::node<Allocate, flow::noop,
                     flow::branch<flow::condition<&allocate>, flow::go<Bind>,
                                  flow::go<ReleaseInode>>>,
          flow::node<Install, flow::noop,
                     flow::branch<flow::condition<&install>, flow::go<Success>,
                                  flow::go<ReleaseBound>>>,
          flow::node<Bind, flow::noop,
                     flow::branch<flow::condition<&bind>, flow::go<Truncating>,
                                  flow::go<ReleaseFile>>>,
          flow::node<Truncating, flow::noop,
                     flow::branch<flow::condition<&truncating>, flow::go<Truncate>,
                                  flow::go<Install>>>,
          flow::node<Truncate, flow::noop,
                     flow::branch<flow::condition<&truncate>, flow::go<Install>,
                                  flow::go<UnlockBound>>>,
          flow::node<UnlockBound, flow::action<&unlock_bound>, flow::go<ReleaseBound>>,
          flow::node<ReleaseBound, flow::action<&release_file>, flow::stop>,
          flow::node<Success, flow::action<&success>, flow::stop>,
          flow::node<ReleaseFile, flow::action<&release_file>, flow::go<ReleaseInode>>,
          flow::node<ReleaseInode, flow::action<&release_inode>, flow::stop>>>;
};

struct CreateNodeFlow
{
  struct Context
  {
    char *path;
    short kind;
    int major, minor;
    xv::fs::Inode *inode = nullptr;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  create(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_create.from_lower(c.path, c.kind, c.major, c.minor, true);
    return c.inode;
  }

  static void
  release(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.inode);
    c.result = 0;
  }
  struct Create;
  struct Release;
  using Graph =
      flow::graph<Create,
                  flow::types<flow::node<Create, flow::noop,
                                         flow::branch<flow::condition<&create>,
                                                      flow::go<Release>, flow::stop>>,
                              flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct DirectoryFlow
{
  struct Context
  {
    const char *path;
    xv::fs::Inode *inode = nullptr;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  lookup(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_lookup.from_lower(c.path, false, true);
    return c.inode;
  }

  static void
  lock(Context &c) noexcept {
    xv::routes::fs_vfs_lock.from_lower(c.inode);
  }

  static bool
  searchable(Context &c) noexcept {
    return xv::routes::fs_inode_kind.from_lower(*c.inode) == T_DIR && xv::routes::fs_vfs_allowed.from_lower(c.inode, 1, false);
  }

  static void
  release(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.inode);
  }

  static void
  commit(Context &c) noexcept {
    xv::routes::fs_vfs_unlock.from_lower(c.inode);
    xv::routes::fs_set_working_directory.from_lower(xv::routes::process_file_context.from_lower(), c.inode);
    c.result = 0;
  }
  struct Lookup;
  struct Lock;
  struct Commit;
  struct Release;
  using Graph = flow::graph<
      Lookup, flow::types<flow::node<Lookup, flow::noop,
                                     flow::branch<flow::condition<&lookup>,
                                                  flow::go<Lock>, flow::stop>>,
                          flow::node<Lock, flow::action<&lock>,
                                     flow::branch<flow::condition<&searchable>,
                                                  flow::go<Commit>, flow::go<Release>>>,
                          flow::node<Commit, flow::action<&commit>, flow::stop>,
                          flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct PipeFlow
{
  struct Context
  {
    xv::memory::AddressSpace &memory;
    uint64 address;
    xv::fs::File *reader = nullptr, *writer = nullptr;
    int first = -1, second = -1;
    unsigned long first_generation = 0, second_generation = 0;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  create(Context &c) noexcept {
    return xv::routes::fs_create_pipe.from_lower(&c.reader, &c.writer);
  }

  static bool
  install_reader(Context &c) noexcept {
    c.first = xv::routes::install_current_fd_from_lower(c.reader, 0, 0, &c.first_generation);
    return c.first >= 0;
  }

  static bool
  install_writer(Context &c) noexcept {
    c.second = xv::routes::install_current_fd_from_lower(c.writer, 0, 0, &c.second_generation);
    return c.second >= 0;
  }

  static bool
  copy_reader(Context &c) noexcept {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.address, &c.first, sizeof(c.first)) >= 0;
  }

  static bool
  copy_writer(Context &c) noexcept {
    return xv::routes::vm_copy_out.from_lower(c.memory, c.address + sizeof(c.first), &c.second,
                                        sizeof(c.second)) >= 0;
  }

  static void
  detach_reader(Context &c) noexcept {
    c.reader = xv::routes::fs_take_fd.from_lower(xv::routes::process_file_context.from_lower(), c.first, c.first_generation);
  }

  static void
  detach_both(Context &c) noexcept {
    c.reader = xv::routes::fs_take_fd.from_lower(xv::routes::process_file_context.from_lower(), c.first, c.first_generation);
    c.writer = xv::routes::fs_take_fd.from_lower(xv::routes::process_file_context.from_lower(), c.second, c.second_generation);
  }

  static void
  release(Context &c) noexcept {
    if (c.reader)
    {
      xv::routes::fs_file_release.from_lower(c.reader);
    }
    if (c.writer)
    {
      xv::routes::fs_file_release.from_lower(c.writer);
    }
  }

  static void
  success(Context &c) noexcept {
    c.result = 0;
  }
  struct Create;
  struct InstallReader;
  struct InstallWriter;
  struct CopyReader;
  struct CopyWriter;
  struct Success;
  struct DetachReader;
  struct DetachBoth;
  struct Release;
  using Graph = flow::graph<
      Create,
      flow::types<
          flow::node<Create, flow::noop,
                     flow::branch<flow::condition<&create>, flow::go<InstallReader>,
                                  flow::stop>>,
          flow::node<InstallReader, flow::noop,
                     flow::branch<flow::condition<&install_reader>,
                                  flow::go<InstallWriter>, flow::go<Release>>>,
          flow::node<InstallWriter, flow::noop,
                     flow::branch<flow::condition<&install_writer>,
                                  flow::go<CopyReader>, flow::go<DetachReader>>>,
          flow::node<CopyReader, flow::noop,
                     flow::branch<flow::condition<&copy_reader>, flow::go<CopyWriter>,
                                  flow::go<DetachBoth>>>,
          flow::node<CopyWriter, flow::noop,
                     flow::branch<flow::condition<&copy_writer>, flow::go<Success>,
                                  flow::go<DetachBoth>>>,
          flow::node<Success, flow::action<&success>, flow::stop>,
          flow::node<DetachReader, flow::action<&detach_reader>, flow::go<Release>>,
          flow::node<DetachBoth, flow::action<&detach_both>, flow::go<Release>>,
          flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct PtyOpenFlow
{
  struct Context
  {
    uint64 address;
    xv::fs::File *master_file, *slave_file;
    xv::drivers::CharacterDevice *master = nullptr, *slave = nullptr;
    int descriptors[2] = {-1, -1};
    unsigned long generations[2]{};
    uint64 result = static_cast<uint64>(-1);
  };

  static void
  allocate(Context &c) noexcept {
    c.master_file = xv::routes::fs_file_allocate.from_lower();
    c.slave_file = xv::routes::fs_file_allocate.from_lower();
  }

  static bool
  create(Context &c) noexcept {
    return c.master_file && c.slave_file &&
           xv::routes::open_pty.local(&c.master, &c.slave);
  }

  static void
  bind(Context &c) noexcept {
    xv::routes::fs_file_bind_endpoint.from_lower(*c.master_file, *c.master);
    xv::routes::fs_file_bind_endpoint.from_lower(*c.slave_file, *c.slave);
  }

  static bool
  install(Context &c) noexcept {
    c.descriptors[0] = xv::routes::install_current_fd_from_lower(c.master_file, 0, 0, &c.generations[0]);
    if (c.descriptors[0] >= 0)
    {
      c.descriptors[1] = xv::routes::install_current_fd_from_lower(c.slave_file, 0, 0, &c.generations[1]);
    }
    return c.descriptors[1] >= 0;
  }

  static bool
  copy(Context &c) noexcept {
    return xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), c.address, c.descriptors,
                                                     sizeof(c.descriptors)) >= 0;
  }

  static void
  detach(Context &c) noexcept {
    if (c.descriptors[0] >= 0)
    {
      c.master_file = xv::routes::fs_take_fd.from_lower(xv::routes::process_file_context.from_lower(), c.descriptors[0], c.generations[0]);
    }
    if (c.descriptors[1] >= 0)
    {
      c.slave_file = xv::routes::fs_take_fd.from_lower(xv::routes::process_file_context.from_lower(), c.descriptors[1], c.generations[1]);
    }
  }

  static void
  release(Context &c) noexcept {
    if (c.master_file)
    {
      xv::routes::fs_file_release.from_lower(c.master_file);
    }
    if (c.slave_file)
    {
      xv::routes::fs_file_release.from_lower(c.slave_file);
    }
  }

  static void
  success(Context &c) noexcept {
    c.result = 0;
  }
  struct Allocate;
  struct Bind;
  struct Install;
  struct Copy;
  struct Success;
  struct Detach;
  struct Release;
  using Graph = flow::graph<
      Allocate,
      flow::types<flow::node<Allocate, flow::action<&allocate>,
                             flow::branch<flow::condition<&create>, flow::go<Bind>,
                                          flow::go<Release>>>,
                  flow::node<Bind, flow::action<&bind>, flow::go<Install>>,
                  flow::node<Install, flow::noop,
                             flow::branch<flow::condition<&install>, flow::go<Copy>,
                                          flow::go<Detach>>>,
                  flow::node<Copy, flow::noop,
                             flow::branch<flow::condition<&copy>, flow::go<Success>,
                                          flow::go<Detach>>>,
                  flow::node<Success, flow::action<&success>, flow::stop>,
                  flow::node<Detach, flow::action<&detach>, flow::go<Release>>,
                  flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct AttributesFlow
{
  struct Context
  {
    const char *path;
    bool ownership;
    int first, second;
    xv::fs::Inode *node = nullptr;
    bool valid = false;
    unsigned uid = 0, gid = 0, mode = 0;
  };

  static bool
  lookup(Context &c) noexcept {
    c.node = xv::routes::fs_vfs_lookup.from_lower(c.path, false, true);
    return c.node;
  }

  static void
  lock(Context &c) noexcept {
    xv::routes::fs_vfs_lock.from_lower(c.node);
  }

  static void
  assess(Context &c) noexcept {
    auto who = xv::routes::process_credentials_snapshot.from_lower();
    auto attributes = xv::routes::fs_inode_attributes.from_lower(*c.node);
    c.valid = !attributes.read_only &&
              (who.effective_uid == 0 || who.effective_uid == attributes.uid);
    c.uid = attributes.uid, c.gid = attributes.gid, c.mode = attributes.mode;
    if (c.ownership)
    {
      c.valid &=
          c.first >= -1 && c.first <= 65534 && c.second >= -1 && c.second <= 65534;
      if (c.first >= 0)
      {
        c.valid &= who.effective_uid == 0 || static_cast<unsigned>(c.first) == c.uid;
        c.uid = c.first;
      }
      if (c.second >= 0)
      {
        bool member = who.effective_gid == static_cast<unsigned>(c.second);
        for (unsigned i = 0; i < who.group_count; ++i)
        {
          member |= who.groups[i] == static_cast<unsigned>(c.second);
        }
        c.valid &= who.effective_uid == 0 || member;
        c.gid = c.second;
      }
    }
    else
    {
      c.valid &= c.first >= 0 && !(c.first & ~07777) &&
                 (!(c.first & 06000) || attributes.kind == T_FILE);
      c.mode = c.first;
      if (who.effective_uid != 0 && (c.mode & 02000))
      {
        bool member = who.effective_gid == c.gid;
        for (unsigned i = 0; i < who.group_count; ++i)
        {
          member |= who.groups[i] == c.gid;
        }
        if (!member)
        {
          c.mode &= ~02000U;
        }
      }
    }
    if (c.ownership)
    {
      c.mode &= ~06000U;
    }
  }

  static bool
  valid(Context &c) noexcept {
    return c.valid;
  }

  static void
  commit(Context &c) noexcept {
    c.valid = xv::routes::fs_inode_set_attributes.from_lower(*c.node, c.uid, c.gid, c.mode);
  }

  static void
  release(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.node);
  }
  struct Lookup;
  struct Lock;
  struct Assess;
  struct Commit;
  struct Release;
  using Graph = flow::graph<
      Lookup, flow::types<flow::node<Lookup, flow::noop,
                                     flow::branch<flow::condition<&lookup>,
                                                  flow::go<Lock>, flow::stop>>,
                          flow::node<Lock, flow::action<&lock>, flow::go<Assess>>,
                          flow::node<Assess, flow::action<&assess>,
                                     flow::branch<flow::condition<&valid>,
                                                  flow::go<Commit>, flow::go<Release>>>,
                          flow::node<Commit, flow::action<&commit>, flow::go<Release>>,
                          flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct AccessFlow
{
  struct Context
  {
    const char *path;
    int mode;
    xv::fs::Inode *inode = nullptr;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  lookup(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_lookup.from_lower(c.path, true, true);
    return c.inode;
  }

  static void
  lock(Context &c) noexcept {
    xv::routes::fs_vfs_lock.from_lower(c.inode);
  }

  static void
  assess(Context &c) noexcept {
    c.result = xv::routes::fs_vfs_allowed.from_lower(c.inode, c.mode, true) ? 0 : -1;
  }

  static void
  release(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.inode);
  }
  struct Lookup;
  struct Lock;
  struct Assess;
  struct Release;
  using Graph = flow::graph<
      Lookup, flow::types<flow::node<Lookup, flow::noop,
                                     flow::branch<flow::condition<&lookup>,
                                                  flow::go<Lock>, flow::stop>>,
                          flow::node<Lock, flow::action<&lock>, flow::go<Assess>>,
                          flow::node<Assess, flow::action<&assess>, flow::go<Release>>,
                          flow::node<Release, flow::action<&release>, flow::stop>>>;
};

struct StatFlow
{
  struct Context
  {
    const char *path;
    uint64 address;
    bool follow;
    struct stat &value;
    xv::fs::Inode *inode = nullptr;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  lookup(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_lookup.from_lower(c.path, false, c.follow);
    return c.inode;
  }

  static void
  lock(Context &c) noexcept {
    c.value = {};
    xv::routes::fs_vfs_lock.from_lower(c.inode);
  }

  static void
  snapshot(Context &c) noexcept {
    c.result = xv::routes::fs_inode_status.from_lower(*c.inode, &c.value);
  }

  static void
  release(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.inode);
  }

  static void
  copy(Context &c) noexcept {
    if (c.result == 0)
    {
      c.result = xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), c.address, &c.value,
                                                           sizeof(c.value));
    }
  }
  struct Lookup;
  struct Lock;
  struct Snapshot;
  struct Release;
  struct Copy;
  using Graph = flow::graph<
      Lookup,
      flow::types<flow::node<Lookup, flow::noop,
                             flow::branch<flow::condition<&lookup>, flow::go<Lock>,
                                          flow::stop>>,
                  flow::node<Lock, flow::action<&lock>, flow::go<Snapshot>>,
                  flow::node<Snapshot, flow::action<&snapshot>, flow::go<Release>>,
                  flow::node<Release, flow::action<&release>, flow::go<Copy>>,
                  flow::node<Copy, flow::action<&copy>, flow::stop>>>;
};

struct UnmountFlow
{
  struct Context
  {
    const char *path;
    int result = -1;
  };

  static void
  unmount(Context &c) noexcept {
    c.result = xv::routes::fs_vfs_unmount.from_lower(c.path);
  }
  struct Unmount;
  using Graph =
      flow::graph<Unmount,
                  flow::types<flow::node<Unmount, flow::action<&unmount>, flow::stop>>>;
};

struct MountInfoFlow
{
  struct Context
  {
    int index;
    uint64 address;
    mount_info &record;
    int result = 0;
  };

  static void
  describe(Context &c) noexcept {
    c.result = xv::routes::fs_vfs_mounts.from_lower(c.index, c.record.path, c.record.type, false, nullptr);
  }

  static bool
  has_result(Context &c) noexcept {
    return c.result != 0;
  }

  static bool
  copy(Context &c) noexcept {
    return xv::routes::vm_copy_out.from_lower(xv::routes::process_memory_from_lower(), c.address, &c.record,
                                                     sizeof(c.record)) >= 0;
  }

  static void
  bad_copy(Context &c) noexcept {
    c.result = -1;
  }
  struct Describe;
  struct Copy;
  struct BadCopy;
  using Graph = flow::graph<
      Describe, flow::types<flow::node<Describe, flow::action<&describe>,
                                       flow::branch<flow::condition<&has_result>,
                                                    flow::go<Copy>, flow::stop>>,
                            flow::node<Copy, flow::noop,
                                       flow::branch<flow::condition<&copy>, flow::stop,
                                                    flow::go<BadCopy>>>,
                            flow::node<BadCopy, flow::action<&bad_copy>, flow::stop>>>;
};

struct ReadlinkFlow
{
  struct Context
  {
    const char *path;
    uint64 address;
    int size;
    xv::fs::Inode *inode = nullptr;
    int result = -1;
  };

  static bool
  lookup(Context &c) noexcept {
    c.inode = xv::routes::fs_vfs_lookup.from_lower(c.path, false, false);
    return c.inode;
  }

  static void
  lock(Context &c) noexcept {
    xv::routes::fs_vfs_lock.from_lower(c.inode);
  }

  static bool
  symlink(Context &c) noexcept {
    return xv::routes::fs_inode_kind.from_lower(*c.inode) == T_SYMLINK;
  }

  static void
  read(Context &c) noexcept {
    c.result = xv::routes::fs_inode_read.from_lower(*c.inode, 1, c.address, 0, c.size);
  }

  static void
  release(Context &c) noexcept {
    xv::routes::fs_vfs_unlock_release.from_lower(c.inode);
  }
  struct Lookup;
  struct Lock;
  struct Read;
  struct Release;
  using Graph = flow::graph<
      Lookup, flow::types<flow::node<Lookup, flow::noop,
                                     flow::branch<flow::condition<&lookup>,
                                                  flow::go<Lock>, flow::stop>>,
                          flow::node<Lock, flow::action<&lock>,
                                     flow::branch<flow::condition<&symlink>,
                                                  flow::go<Read>, flow::go<Release>>>,
                          flow::node<Read, flow::action<&read>, flow::go<Release>>,
                          flow::node<Release, flow::action<&release>, flow::stop>>>;
};

} // namespace

uint64
sys_open(void) {
  char path[MAXPATH];
  int mode;
  argument_integer(1, &mode);
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  OpenFlow::Context context{path, mode};
  (void)OpenFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_mkdir(void) {
  char path[MAXPATH];
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  CreateNodeFlow::Context context{path, T_DIR, 0, 0};
  (void)CreateNodeFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_mknod(void) {
  char path[MAXPATH];
  int major, minor;
  argument_integer(1, &major);
  argument_integer(2, &minor);
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  CreateNodeFlow::Context context{path, T_DEVICE, major, minor};
  (void)CreateNodeFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_chdir(void) {
  char path[MAXPATH];
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  DirectoryFlow::Context context{path};
  (void)DirectoryFlow::Graph::run<0>(context);
  return context.result;
}

namespace
{
struct ArgumentVector
{
  struct CopyFlow;
  char *items[MAXARG]{};

  ~ArgumentVector() {
    for (auto *item : items)
    {
      if (item)
      {
        xv::routes::memory_free_page.from_lower(item, 0);
      }
    }
  }

  bool copy(uint64 address);
};

struct ArgumentVector::CopyFlow
{
  struct Context
  {
    ArgumentVector &owner;
    uint64 address;
    unsigned index = 0;
    uint64 argument = 0;
    bool result = false;
  };

  static bool
  present(Context &c) noexcept {
    return c.address != 0;
  }

  static bool
  fetch(Context &c) noexcept {
    return c.address <= ~0UL - c.index * sizeof(uint64) &&
           fetch_address(c.address + c.index * sizeof(uint64), &c.argument) >= 0;
  }

  static bool
  terminated(Context &c) noexcept {
    return c.argument == 0;
  }

  static bool
  capacity(Context &c) noexcept {
    return c.index != MAXARG - 1;
  }

  static bool
  allocate(Context &c) noexcept {
    c.owner.items[c.index] = static_cast<char *>(xv::routes::memory_allocate_page.from_lower(0));
    return c.owner.items[c.index];
  }

  static bool
  copy_string(Context &c) noexcept {
    return fetch_string(c.argument, c.owner.items[c.index], PGSIZE) >= 0;
  }

  static void
  advance(Context &c) noexcept {
    ++c.index;
  }

  static void
  success(Context &c) noexcept {
    c.result = true;
  }
  struct Present;
  struct Fetch;
  struct Terminated;
  struct Capacity;
  struct Allocate;
  struct CopyString;
  struct Advance;
  struct Success;
  using Graph = flow::graph<
      Present,
      flow::types<flow::node<Present, flow::noop,
                             flow::branch<flow::condition<&present>, flow::go<Fetch>,
                                          flow::stop>>,
                  flow::node<Fetch, flow::noop,
                             flow::branch<flow::condition<&fetch>, flow::go<Terminated>,
                                          flow::stop>>,
                  flow::node<Terminated, flow::noop,
                             flow::branch<flow::condition<&terminated>,
                                          flow::go<Success>, flow::go<Capacity>>>,
                  flow::node<Capacity, flow::noop,
                             flow::branch<flow::condition<&capacity>,
                                          flow::go<Allocate>, flow::stop>>,
                  flow::node<Allocate, flow::noop,
                             flow::branch<flow::condition<&allocate>,
                                          flow::go<CopyString>, flow::stop>>,
                  flow::node<CopyString, flow::noop,
                             flow::branch<flow::condition<&copy_string>,
                                          flow::go<Advance>, flow::stop>>,
                  flow::node<Advance, flow::action<&advance>, flow::go<Fetch>>,
                  flow::node<Success, flow::action<&success>, flow::stop>>>;
};

bool
ArgumentVector::copy(uint64 address) {
  CopyFlow::Context context{*this, address};
  (void)CopyFlow::Graph::run<0>(context);
  return context.result;
}

struct ExecuteImageFlow
{
  struct Context
  {
    const char *path;
    uint64 arguments, environment;
    ArgumentVector &argv, &envp;
    uint64 result = static_cast<uint64>(-1);
  };

  static bool
  arguments(Context &c) noexcept {
    return c.argv.copy(c.arguments);
  }

  static bool
  environment(Context &c) noexcept {
    return !c.environment || c.envp.copy(c.environment);
  }

  static void
  execute(Context &c) noexcept {
    c.result = xv::routes::process_execute.from_lower(c.path, c.argv.items, c.envp.items);
  }
  struct Arguments;
  struct Environment;
  struct Execute;
  using Graph = flow::graph<
      Arguments,
      flow::types<flow::node<Arguments, flow::noop,
                             flow::branch<flow::condition<&arguments>,
                                          flow::go<Environment>, flow::stop>>,
                  flow::node<Environment, flow::noop,
                             flow::branch<flow::condition<&environment>,
                                          flow::go<Execute>, flow::stop>>,
                  flow::node<Execute, flow::action<&execute>, flow::stop>>>;
};

uint64
execute_image(bool with_environment) {
  char path[MAXPATH];
  uint64 arguments, environment = 0;
  argument_address(1, &arguments);
  if (with_environment)
  {
    argument_address(2, &environment);
  }
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  ArgumentVector argv, envp;
  ExecuteImageFlow::Context context{path, arguments, environment, argv, envp};
  (void)ExecuteImageFlow::Graph::run<0>(context);
  return context.result;
}
} // namespace

uint64
sys_exec() {
  return execute_image(false);
}

uint64
sys_execve() {
  return execute_image(true);
}

uint64
sys_fexecve() {
  int descriptor;
  uint64 arguments, environment;
  argument_integer(0, &descriptor);
  argument_address(1, &arguments);
  argument_address(2, &environment);
  ArgumentVector argv, envp;
  if (!argv.copy(arguments) || (environment && !envp.copy(environment)))
  {
    return -1;
  }
  auto *file = xv::routes::process_pin_current_file.from_lower(descriptor);
  if (!file)
  {
    return -1;
  }
  xv::routes::fs_file_retain.from_lower(file);
  auto image = xv::routes::fs_executable_image.from_lower(file);
  int result = image.bytes ? xv::routes::process_load_current_executable.from_lower(
                                 image.bytes, image.length, image.name, argv.items, envp.items)
                           : -1;
  xv::routes::fs_file_release.from_lower(file);
  return result;
}

uint64
sys_pipe(void) {
  uint64 address;
  argument_address(0, &address);
  PipeFlow::Context context{xv::routes::process_memory_from_lower(), address};
  (void)PipeFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_openpty(void) {
  uint64 address;
  argument_address(0, &address);
  PtyOpenFlow::Context context{address};
  (void)PtyOpenFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_fcntl(void) {
  xv::fs::File *file;
  int descriptor, command, flags = 0;
  argument_integer(1, &command);
  if (command == F_SETFL || command == F_SETFD || command == F_DUPFD ||
      command == F_DUPFD_CLOEXEC)
  {
    argument_integer(2, &flags);
  }
  if (argfd(0, &descriptor, &file) < 0)
  {
    return -EBADF;
  }
  if (command == F_DUPFD || command == F_DUPFD_CLOEXEC)
  {
    if (flags < 0 || flags >= NOFILE)
    {
      return -EINVAL;
    }
    auto *owned = xv::routes::fs_file_retain.from_lower(file);
    int result = xv::routes::install_current_fd_from_lower(
        owned, command == F_DUPFD_CLOEXEC ? FD_CLOEXEC : 0, flags);
    if (result < 0)
    {
      xv::routes::fs_file_release.from_lower(owned);
    }
    return result < 0 ? -EMFILE : result;
  }
  if (command == F_SETFD && (flags & ~FD_CLOEXEC))
  {
    return -EINVAL;
  }
  if (command == F_GETFD)
  {
    return xv::routes::fs_get_fd_flags.from_lower(xv::routes::process_file_context.from_lower(), descriptor);
  }
  if (command == F_SETFD)
  {
    return xv::routes::fs_set_fd_flags.from_lower(xv::routes::process_file_context.from_lower(), descriptor, flags);
  }
  return xv::routes::fs_file_fcntl.from_lower(file, command, static_cast<unsigned>(flags));
}

uint64
sys_ioctl(void) {
  xv::fs::File *file;
  int request;
  uint64 argument;
  argument_integer(1, &request);
  argument_address(2, &argument);
  if (argfd(0, nullptr, &file) < 0)
  {
    return -1;
  }
  return xv::routes::fs_file_ioctl.from_lower(file, static_cast<unsigned>(request), argument);
}

namespace
{
uint64
system_power(bool restart) {
  if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0)
  {
    return -EPERM;
  }
  if (!xv::routes::drivers_can_power_off.local())
  {
    return -ENODEV;
  }
  const char *name = restart ? "reboot" : "poweroff";
  // Keep scheduling enabled: userspace filesystem workers must complete sync.
  xv::print::printk("%s: syncing filesystems\n", name);
  if (xv::routes::fs_vfs_synchronize_services.from_lower() < 0)
  {
    return -EIO;
  }
  xv::print::printk("%s: filesystem sync complete; %s\n", name,
                    restart ? "rebooting" : "powering off");
  if (restart)
  {
    xv::routes::drivers_reboot.local();
    __builtin_unreachable();
  }
  xv::routes::drivers_power_off.local();
  __builtin_unreachable();
}
} // namespace

uint64
sys_poweroff() {
  return system_power(false);
}

uint64
sys_reboot() {
  return system_power(true);
}

uint64
sys_sync(void) {
  return xv::routes::fs_vfs_synchronize_services.from_lower();
}

namespace
{
uint64
attributes(bool ownership) {
  char path[MAXPATH];
  int first, second = -1;
  argument_integer(1, &first);
  if (ownership)
  {
    argument_integer(2, &second);
  }
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  AttributesFlow::Context context{path, ownership, first, second};
  (void)AttributesFlow::Graph::run<0>(context);
  return context.valid ? 0 : -1;
}
} // namespace

uint64
sys_chmod() {
  return attributes(false);
}

uint64
sys_chown() {
  return attributes(true);
}

uint64
sys_access() {
  char path[MAXPATH];
  int mode;
  argument_integer(1, &mode);
  if ((mode & ~7) || argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  AccessFlow::Context context{path, mode};
  (void)AccessFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_stat() {
  char path[MAXPATH];
  uint64 address;
  argument_address(1, &address);
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  struct stat value;
  StatFlow::Context context{path, address, true, value};
  (void)StatFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_rename() {
  char old[MAXPATH], next[MAXPATH];
  if (argument_string(0, old, MAXPATH) <= 0 || argument_string(1, next, MAXPATH) <= 0)
  {
    return -1;
  }
  const char *paths[] = {old, next};
  for (const char *path : paths)
  {
    unsigned component = 0;
    for (const char *p = path; *p; ++p)
    {
      if (*p == '/')
      {
        component = 0;
      }
      else
      {
        ++component;
      }
    }
    if (!component)
    {
      return -1;
    }
  }
  return xv::routes::fs_vfs_rename.from_lower(old, next);
}

uint64
sys_fsregister() {
  if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0)
  {
    return -1;
  }
  uint64 address;
  argument_address(0, &address);
  xv::userfs::Registration registration;
  if (xv::routes::process_copy_in.from_lower(&registration, true, address, sizeof(registration)) < 0)
  {
    return -1;
  }
  auto *file = xv::routes::fs_register_userfs.from_lower(registration);
  if (!file)
  {
    return -1;
  }
  int fd = fdalloc(file);
  if (fd < 0)
  {
    xv::routes::fs_file_release.from_lower(file);
  }
  else
  {
    xv::routes::process_task_mark_filesystem_worker.from_lower();
  }
  return fd;
}

uint64
sys_fsserve() {
  if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0)
  {
    return -1;
  }
  char path[MAXPATH];
  if (argument_string(0, path, sizeof(path)) <= 0)
  {
    return -1;
  }
  auto *file = xv::routes::fs_create_userfs.from_lower();
  if (!file)
  {
    return -1;
  }
  unsigned long generation = 0;
  xv::routes::fs_file_retain.from_lower(
      file); // Keep the endpoint alive while mounting after publication.
  int fd = xv::routes::install_current_fd_from_lower(file, 0, 0, &generation);
  if (fd < 0)
  {
    xv::routes::fs_file_release.from_lower(file);
    xv::routes::fs_file_release.from_lower(file);
    return -1;
  }
  bool mounted = xv::routes::fs_mount_userfs.from_lower(*file, path);
  xv::routes::fs_file_release.from_lower(file);
  if (!mounted)
  {
    xv::routes::close_current_fd_from_lower(fd, generation);
    return -1;
  }
  xv::routes::process_task_mark_filesystem_worker.from_lower();
  return fd;
}

uint64
sys_mount() {
  if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0)
  {
    return -1;
  }
  char path[MAXPATH], type[32];
  if (argument_string(0, type, sizeof(type)) < 0 ||
      argument_string(1, path, sizeof(path)) < 0 || !type[0])
  {
    return -1;
  }
  return xv::routes::mount_managed.from_lower(type, path, nullptr, nullptr);
}

uint64
sys_mountfs() {
  if (xv::routes::process_credentials_snapshot.from_lower().effective_uid)
  {
    return -1;
  }
  char type[32], path[MAXPATH], source[128]{}, options[256]{};
  uint64 source_address, options_address;
  argument_address(2, &source_address);
  argument_address(3, &options_address);
  if (argument_string(0, type, sizeof(type)) < 0 || !type[0] ||
      argument_string(1, path, sizeof(path)) < 0 ||
      (source_address && argument_string(2, source, sizeof(source)) < 0) ||
      (options_address && argument_string(3, options, sizeof(options)) < 0))
  {
    return -1;
  }
  return xv::routes::mount_managed.from_lower(type, path, source, options);
}

uint64
sys_umount() {
  if (xv::routes::process_credentials_snapshot.from_lower().effective_uid != 0)
  {
    return -1;
  }
  char path[MAXPATH];
  if (argument_string(0, path, sizeof(path)) < 0)
  {
    return -1;
  }
  UnmountFlow::Context context{path};
  (void)UnmountFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_mountinfo() {
  int index;
  uint64 address;
  argument_integer(0, &index);
  argument_address(1, &address);
  if (index < 0)
  {
    return -1;
  }
  mount_info record{};
  MountInfoFlow::Context context{index, address, record};
  (void)MountInfoFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_lseek() {
  xv::fs::File *file;
  uint64 offset;
  int origin;
  argument_address(1, &offset);
  argument_integer(2, &origin);
  return argfd(0, nullptr, &file) < 0
             ? -1
             : xv::routes::fs_file_seek.from_lower(file, static_cast<long>(offset), origin);
}

uint64
sys_ftruncate() {
  xv::fs::File *file;
  uint64 size;
  argument_address(1, &size);
  return size > 0x7fffffffUL || argfd(0, nullptr, &file) < 0
             ? -1
             : xv::routes::fs_file_resize.from_lower(file, size);
}

uint64
sys_fsync() {
  xv::fs::File *file;
  return argfd(0, nullptr, &file) < 0 ? -1 : xv::routes::fs_file_sync.from_lower(file);
}

uint64
sys_symlink() {
  char target[MAXPATH], path[MAXPATH];
  if (argument_string(0, target, sizeof(target)) < 0 ||
      argument_string(1, path, sizeof(path)) < 0)
  {
    return -1;
  }
  return xv::routes::fs_vfs_symlink.from_lower(target, path);
}

uint64
sys_readlink() {
  char path[MAXPATH];
  uint64 address;
  int size;
  argument_address(1, &address);
  argument_integer(2, &size);
  if (size < 0 || argument_string(0, path, sizeof(path)) < 0)
  {
    return -1;
  }
  ReadlinkFlow::Context context{path, address, size};
  (void)ReadlinkFlow::Graph::run<0>(context);
  return context.result;
}

uint64
sys_lstat() {
  char path[MAXPATH];
  uint64 address;
  argument_address(1, &address);
  if (argument_string(0, path, MAXPATH) < 0)
  {
    return -1;
  }
  struct stat value;
  StatFlow::Context context{path, address, false, value};
  (void)StatFlow::Graph::run<0>(context);
  return context.result;
}

XV_BOOT_SYSCALL(execve)
XV_BOOT_SYSCALL(chmod)
XV_BOOT_SYSCALL(chown)
XV_BOOT_SYSCALL(access)
XV_BOOT_SYSCALL(lseek)
XV_BOOT_SYSCALL(ftruncate)
XV_BOOT_SYSCALL(fsync)
XV_BOOT_SYSCALL(readlink)
XV_BOOT_SYSCALL(lstat)
XV_BOOT_SYSCALL(getdents64)
XV_BOOT_SYSCALL(symlink)
XV_BOOT_SYSCALL(rename)
XV_BOOT_SYSCALL(mount)
XV_BOOT_SYSCALL(fsserve)
XV_BOOT_SYSCALL(fsregister)
XV_BOOT_SYSCALL(fexecve)
XV_BOOT_SYSCALL(mountfs)
XV_BOOT_SYSCALL(kmod)
XV_BOOT_SYSCALL(umount)
XV_BOOT_SYSCALL(mountinfo)
XV_BOOT_SYSCALL(stat)
XV_BOOT_SYSCALL(openpty)
XV_BOOT_SYSCALL(fcntl)
XV_BOOT_SYSCALL(pipe)
XV_BOOT_SYSCALL(read, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(exec)
XV_BOOT_SYSCALL(fstat)
XV_BOOT_SYSCALL(chdir)
XV_BOOT_SYSCALL(dup)
XV_BOOT_SYSCALL(open)
XV_BOOT_SYSCALL(write, RestartOnStop | RestartOnSignal)
XV_BOOT_SYSCALL(mknod)
XV_BOOT_SYSCALL(unlink)
XV_BOOT_SYSCALL(link)
XV_BOOT_SYSCALL(mkdir)
XV_BOOT_SYSCALL(close)
XV_BOOT_SYSCALL(sync)
XV_BOOT_SYSCALL(poweroff)
XV_BOOT_SYSCALL(reboot)
XV_BOOT_SYSCALL(ioctl)
} // namespace xv::syscall
