module;
#include "kernel/io/filesystem_types.h"

module xv.fs:descriptor_platform;

import :file;
import :vfs;

namespace xv::fs::detail
{
xv::fs::File *retain_file(xv::fs::File *file);
void release_file(xv::fs::File *file);
bool file_info(xv::fs::File *file, xv::fs::FileInfo &result);
xv::fs::Inode *retain_inode(xv::fs::Inode *node);
void release_inode(xv::fs::Inode *node);
[[noreturn]] void resource_fail(const char *message);
} // namespace xv::fs::detail
