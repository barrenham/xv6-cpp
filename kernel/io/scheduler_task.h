#pragma once

namespace xv::scheduling
{
// Scheduler-owned queue state and a process-owned execution token.
class Task;

struct Execution
{
  void *token = nullptr;
};
}
