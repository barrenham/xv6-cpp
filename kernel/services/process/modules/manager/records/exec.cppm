module xv.process:manager.records.exec;

import :exec;
import :manager.records.bindings;

namespace xv::process
{
struct ExecStateRecord
{
  ExecSnapshot exec_snapshot_;
};
using ExecStateManager = TaskRecordManager<ExecStateRecord, TaskRecordSlot::Exec>;
}
