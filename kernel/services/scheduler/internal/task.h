#pragma once
#include "kernel/io/scheduler_task.h"
#include "kernel/services/scheduler/modules/policies/scheduling_policy.h"

namespace xv::scheduling
{
class Task final
{
public:
  constexpr explicit Task(Execution execution) : execution(execution)
  {
    entity.owner = this;
  }

  Execution execution;
  Entity entity{};
  Task *next = nullptr;
  bool queued = false;
  bool dispatching = false;
  // The process owns one reference. Dispatch pins the task through accounting.
  unsigned references = 1;
  int hart = -1;
};
}
