module;
#include "kernel/io/filesystem_types.h"

module xv.fs;

import :descriptor_platform;
import :file;
import :vfs;
import xv.print;

namespace xv::fs::detail
{
xv::fs::File *retain_file(xv::fs::File *file)
{
  return files().retain(file);
}

bool file_info(xv::fs::File *file, xv::fs::FileInfo &result)
{ return files().describe(file, result); }

void release_file(xv::fs::File *file)
{
  files().release(file);
}

xv::fs::Inode *retain_inode(xv::fs::Inode *node)
{
  return filesystem().retain(node);
}

void release_inode(xv::fs::Inode *node)
{
  filesystem().release(node);
}

[[noreturn]] void resource_fail(const char *message)
{
  xv::print::panic(message);
}
} // namespace xv::fs::detail
