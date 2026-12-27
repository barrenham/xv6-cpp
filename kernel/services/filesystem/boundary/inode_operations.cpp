module;
#include "kernel/io/filesystem_types.h"

module xv.fs;
import :filesystem;
import :file;
import xv.object_routes;

namespace xv::fs
{
bool inode_read_only(Inode &inode)
{
  return inode.owner().read_only();
}

InodeAttributes inode_attributes(Inode &inode)
{
  return {inode.kind(), inode.uid(), inode.gid(), inode.mode(), inode.owner().read_only()};
}

bool inode_same(Inode &first, Inode &second)
{
  return &first.owner() == &second.owner() && first.number() == second.number();
}

bool inode_truncate_for_open(Inode &inode)
{
  if (inode.owner().resize_file(&inode, 0) < 0)
    return false;
  if (inode.mode() & 06000)
    inode.owner().attributes(&inode, inode.uid(), inode.gid(), inode.mode() & ~06000U);
  return true;
}

bool inode_set_attributes(Inode &inode, unsigned uid, unsigned gid, unsigned mode)
{
  return inode.owner().attributes(&inode, uid, gid, mode);
}

int inode_status(Inode &inode, Stat *result)
{
  return inode.owner().status(&inode, result);
}

int inode_read(Inode &inode, int user, unsigned long destination, unsigned offset, unsigned count)
{
  return inode.owner().read(&inode, user, destination, offset, count);
}

ExecutableImage executable_image(File *file)
{
  return xv::routes::io_object_executable_image.send(files().object(file));
}
}
