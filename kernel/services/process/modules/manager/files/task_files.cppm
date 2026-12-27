module;
#include "kernel/io/filesystem_types.h"

module xv.process:manager.files.records;

import :manager.records.bindings;

namespace xv::process
{
struct TaskFilesRecord
{
  bool filesystem_worker_ = false;
  xv::fs::FilePins *file_pins_ = nullptr;
};
using TaskFilesManager = TaskRecordManager<TaskFilesRecord, TaskRecordSlot::Files>;

}
