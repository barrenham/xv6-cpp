module;
#include "kernel/io/filesystem_types.h"

module xv.process;

import :api;
import :arch;
import :lifecycle;
import xv.kernel_services;

namespace xv::process
{
xv::fs::ProcessFiles &file_context()
{
  return current()->file_context();
}

xv::fs::File *pin_current_file(int descriptor)
{
  return current()->pin_file(descriptor);
}
}
