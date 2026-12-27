module;
#include "kernel/services/scheduler/modules/policies/scheduling_policy.h"
module xv.scheduler:cfs_policy;

import :policy_queue;

namespace xv::scheduler
{
// Initial boot policy; live changes, exclusion and accounting use the shared
// PolicyReadyQueue adapter and the architecture-independent RunQueue model.
class CfsPolicy final : public PolicyReadyQueue
{
public:
  constexpr CfsPolicy() : PolicyReadyQueue(xv::scheduling::Kind::Cfs) {}
};
} // namespace xv::scheduler
