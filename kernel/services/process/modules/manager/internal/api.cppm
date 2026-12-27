module;
#include "kernel/services/process/boundary/status.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/routing/boundary/upper/kernel_work.h"

module xv.process:manager;

import :manager.records.bindings;
import :manager.records.execution;
import :manager.records.exec;
import :manager.records.signals;
import :manager.threads.records;
import :manager.files.records;
import xv.message_router;

namespace xv::process
{
class Process;
class PollWait;

using xv::process::TaskRecordBindings;
using xv::process::TaskRecordManager;
using xv::process::TaskRecordSlot;
using xv::process::ExecutionStateManager;
using xv::process::SignalStateManager;
using xv::process::ThreadStateManager;
using xv::process::TaskFilesManager;
using xv::process::ExecStateManager;
using xv::process::ExecSnapshot;
using xv::process::ProcessResources;
}

namespace xv::process::internal
{
using ProcessInfo = xv::process_abi::ProcessInfo;
using ThreadInfo = xv::process_abi::ThreadInfo;

#define XV_PROCESS_ROUTE(name, signature) inline constinit xv::routes::Request<signature> name;
#include "kernel/services/process/modules/manager/internal/lifecycle_routes.inc"
#undef XV_PROCESS_ROUTE

void prepare_wait(void *channel, bool interruptible);
void sleep_current();
void wire_poll_routes();

inline constinit xv::routes::Request<void(void *)> wake_one;
inline constinit xv::routes::Request<PollWait()> create_poll_wait;
inline constinit xv::routes::Request<void(unsigned long)> expire_timers;
inline constinit xv::routes::Request<unsigned long()> next_timer;
}
