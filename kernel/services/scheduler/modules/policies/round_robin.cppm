module;
#include "kernel/services/scheduler/modules/policies/scheduling_policy.h"
module xv.scheduler:round_robin;

import :policy_queue;

namespace xv::scheduler
{
// FIFO dispatch; the queue adapter preserves preemption on every timer tick.
class RoundRobinPolicy final : public PolicyReadyQueue
{
public:
  constexpr RoundRobinPolicy() : PolicyReadyQueue(xv::scheduling::Kind::RoundRobin) {}
};
} // namespace xv::scheduler
