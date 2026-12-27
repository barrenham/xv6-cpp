module;
#include "kernel/io/filesystem_types.h"
#include "tests/process_test_hooks.h"
#include <cstdlib>

module xv.fs;
import :descriptor_platform;

namespace xv::fs::detail
{
void *allocate_descriptor_block(unsigned long bytes, unsigned long)
{
  return test_descriptor_allocation_allowed() ? std::malloc(bytes) : nullptr;
}

void free_descriptor_block(void *block)
{
  std::free(block);
}

xv::fs::File *retain_file(xv::fs::File *file)
{
  return static_cast<xv::fs::File *>(test_retain_file(file));
}

bool file_info(xv::fs::File *file, xv::fs::FileInfo &result)
{ result = {}; result.identity = reinterpret_cast<unsigned long>(file); return file != nullptr; }

void release_file(xv::fs::File *file)
{
  test_release_file(file);
}

xv::fs::Inode *retain_inode(xv::fs::Inode *node)
{
  return static_cast<xv::fs::Inode *>(test_retain_inode(node));
}

void release_inode(xv::fs::Inode *node)
{
  test_release_inode(node);
}

[[noreturn]] void resource_fail(const char *message)
{
  test_resource_fail(message);
}
} // namespace xv::fs::detail
