module xv.process:manager.records.signals;

import :signals;
import :manager.records.bindings;

namespace xv::process
{
struct SignalStateRecord
{
  int killed = 0;
  PendingSignals pending_signals_;
  unsigned long signal_frames_[16]{};
  unsigned signal_depth_ = 0;
  unsigned suspend_mask_ = 0;
  bool suspended_mask_ = false;
  bool suspend_restarted_ = false;
  bool syscall_interrupted_ = false;
  int stop_signal_ = 0;
};
using SignalStateManager = TaskRecordManager<SignalStateRecord, TaskRecordSlot::Signals>;
}
