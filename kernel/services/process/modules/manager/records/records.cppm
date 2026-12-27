module xv.process:manager.records;

import :manager.records.bindings;
import :manager.records.execution;
import :manager.records.exec;
import :manager.records.signals;
import :manager.threads.records;
import :manager.files.records;

namespace xv::process
{
using xv::process::TaskRecordBindings;
using xv::process::TaskRecordManager;
using xv::process::TaskRecordSlot;
using xv::process::ExecutionStateManager;
using xv::process::SignalStateManager;
using xv::process::ThreadStateManager;
using xv::process::TaskFilesManager;
using xv::process::ExecStateManager;
using xv::process::ProcessResources;
}
