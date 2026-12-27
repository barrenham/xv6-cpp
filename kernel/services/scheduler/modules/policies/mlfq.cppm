module;
#include "kernel/services/scheduler/shared/scheduling_policy.h"
module xv.scheduler:mlfq_policy;

import :queues_api;

namespace xv::scheduler
{
// Initial three-level feedback policy; shared accounting preserves CPU allotments
// across yields, and the model performs periodic priority boosting.
class MlfqPolicy final : public PolicyReadyQueue
{
public:
  constexpr MlfqPolicy() : PolicyReadyQueue(xv::scheduling::Kind::Feedback) {}
};
} // namespace xv::scheduler
