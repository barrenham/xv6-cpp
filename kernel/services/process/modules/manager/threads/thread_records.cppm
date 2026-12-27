module;
#include "kernel/io/address_space_handle.h"
#include "kernel/io/filesystem_types.h"

module xv.process:manager.threads.records;

import :credentials;
import :manager.records.bindings;

namespace xv::process
{
class Process;
using xv::memory::AddressSpace;

// One owner for resources shared by all execution contexts of a process.
// Lifecycle code allocates this separately from each schedulable descriptor.
struct ProcessResources
{
  AddressSpace *memory = nullptr;
  Credentials credentials;
  xv::fs::ProcessFiles *files = nullptr;
  unsigned references = 1;
  int group_pid = 0;
  Process *leader = nullptr;
  Process *threads[32]{};
  unsigned slots = 1, live = 1, creating = 0;
  unsigned stopped = 0;
  bool stop_reported = false, continue_pending = false;
  int exec_owner = 0;
  bool threaded = false;
  unsigned long exit_request = 0;
  void *user_info = nullptr;
};

struct ThreadStateRecord
{
  ProcessResources *resources_ = nullptr;
  unsigned thread_slot_ = 0;
  unsigned long thread_result_ = 0;
  int thread_joiner_ = 0, joining_tid_ = 0;
  bool thread_joined_ = false;
  int xstate = 0;
  int exit_signal_ = 0;
};
using ThreadStateManager = TaskRecordManager<ThreadStateRecord, TaskRecordSlot::Thread>;

}
