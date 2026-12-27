module;
#include "kernel/io/filesystem_types.h"

module xv.process;
import :manager;

import :api;
import :arch;
import :lifecycle;
import xv.kernel_services;

namespace xv::process
{
xv::fs::ProcessFiles &file_context()
{
  return internal::file_context(*current());
}

xv::fs::File *pin_current_file(int descriptor)
{
  return internal::pin_file(*current(), descriptor);
}
}
