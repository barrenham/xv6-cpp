module;
#include "kernel/io/filesystem_types.h"

module xv.process:manager.files.pins;
import :manager.records;

import :lifecycle;
import :manager;
import xv.kernel_services;

namespace xv::process::internal
{
xv::fs::File *pin_file(Process &process, int descriptor)
{
  auto *pins = TaskFilesManager::of(process).file_pins_;
  return pins ? xv::routes::fs_pin_fd.send(file_context(process), *pins, descriptor) : nullptr;
}

void clear_file_pins(Process &process)
{
  if (auto *pins = TaskFilesManager::of(process).file_pins_)
    xv::routes::fs_clear_fd_pins.send(*pins);
}
}
