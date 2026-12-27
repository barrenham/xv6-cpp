module;
#include "kernel/io/filesystem_types.h"

module xv.process:manager.files.pins;

import :lifecycle;
import :manager;
import xv.kernel_services;

namespace xv::process
{
xv::fs::File *Process::pin_file(int descriptor)
{
  return TaskFilesManager::of(*this).file_pins_ ? xv::routes::fs_pin_fd.send(file_context(), *TaskFilesManager::of(*this).file_pins_, descriptor) : nullptr;
}

void Process::clear_file_pins()
{
  if (TaskFilesManager::of(*this).file_pins_)
    xv::routes::fs_clear_fd_pins.send(*TaskFilesManager::of(*this).file_pins_);
}

}
