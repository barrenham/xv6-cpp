module xv.process:manager.records.bindings;

import :task_tokens;

namespace xv::process
{
enum class TaskRecordSlot { Execution, Signals, Thread, Files, Exec, Wait, Membership, Family, Count };

class TaskRecordBindings
{
public:
  ProcessToken identity() const { return identity_; }

private:
  friend class ProcessStore;
  friend class PagedProcessStore;
  template <class, TaskRecordSlot> friend class TaskRecordManager;

  ProcessToken identity_;
  void *owner_ = nullptr;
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

  static Token attach(TaskRecordBindings &bindings, Record &record)
  {
    entry(bindings) = &record;
    return {bindings.identity()};
  }

  template <class ProcessType>
  static Token token(const ProcessType &process)
  {
    return {process.task_token()};
  }

  template <class ProcessType>
  static Record *borrow(const ProcessType &process, Token wanted)
  {
    const auto &bindings = process.task_records();
    return wanted.task && bindings.identity() == wanted.task
               ? static_cast<Record *>(entry(bindings))
               : nullptr;
  }

  template <class ProcessType>
  static Record &of(const ProcessType &process)
  {
    return *static_cast<Record *>(entry(process.task_records()));
  }

private:
  static constexpr unsigned Index = static_cast<unsigned>(Slot);
  static void *&entry(TaskRecordBindings &bindings) { return bindings.records_[Index]; }
  static void *entry(const TaskRecordBindings &bindings) { return bindings.records_[Index]; }
};
}
