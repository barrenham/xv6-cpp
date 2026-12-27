module xv.process:manager.records.bindings;

import :task_tokens;

namespace xv::process
{
class Process;

enum class TaskRecordSlot { Execution, Signals, Thread, Files, Exec, Wait, Membership, Family, Count };

class TaskRecordBindings
{
public:
  static const TaskRecordBindings &of(const Process &process);

private:
  template <class, TaskRecordSlot> friend class TaskRecordManager;

  void *records_[static_cast<unsigned>(TaskRecordSlot::Count)]{};
};

template <class Record, TaskRecordSlot Slot>
class TaskRecordManager
{
public:
  struct Token
  {
    ProcessToken task;
  };

  static void attach(TaskRecordBindings &bindings, Record &record)
  {
    entry(bindings) = &record;
  }

  template <class ProcessType>
  static Token token(const ProcessType &process)
  {
    return {process.task_token()};
  }

  template <class ProcessType>
  static Record *borrow(const ProcessType &process, Token wanted)
  {
    return wanted.task && process.task_token() == wanted.task
               ? static_cast<Record *>(entry(TaskRecordBindings::of(process)))
               : nullptr;
  }

  template <class ProcessType>
  static Record &of(const ProcessType &process)
  {
    return *static_cast<Record *>(entry(TaskRecordBindings::of(process)));
  }

private:
  static constexpr unsigned Index = static_cast<unsigned>(Slot);
  static void *&entry(TaskRecordBindings &bindings) { return bindings.records_[Index]; }
  static void *entry(const TaskRecordBindings &bindings) { return bindings.records_[Index]; }
};
}
