module xv.process:manager.wait.records;

import :manager.records.bindings;
import :poll_wait;

namespace xv::process
{
class Process;

struct WaitStateRecord
{
  void *chan = nullptr;
  bool interruptible_ = false;
  void *wait_key_ = nullptr;
  Process *wait_next_ = nullptr;
  Process *word_wait_next_ = nullptr;
  unsigned long word_wait_address_ = 0;
  bool word_woken_ = false, word_waiting_ = false;
  unsigned poll_slots_ = 0;
  alignas(PollWait) unsigned char poll_storage_[sizeof(PollWait) * PollWait::ReservedWaits];
};
using WaitStateManager = TaskRecordManager<WaitStateRecord, TaskRecordSlot::Wait>;

}
