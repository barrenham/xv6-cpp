module xv.process:manager.records.owner;

import :lifecycle;
import :manager.records.bindings;

namespace xv::process
{
class TaskRecordOwner : public Process
{
public:
  TaskRecordBindings records;

protected:
  constexpr TaskRecordOwner() = default;
  ~TaskRecordOwner() = default;
};
}
