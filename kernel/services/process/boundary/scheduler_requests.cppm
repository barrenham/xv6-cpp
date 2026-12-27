module;
#include "kernel/routing/boundary/contracts/bound_request.h"
module xv.process:scheduler_requests;

import :lifecycle;

namespace xv::process
{
class Scheduler
{
public:

  Scheduler(const Scheduler &) = delete;
  Scheduler &operator=(const Scheduler &) = delete;
  virtual const char *name() const = 0;
  [[noreturn]] virtual void run() = 0;
  // Requires current process lock held, interrupts disabled, no other locks.
  virtual void suspend() = 0;
  virtual void yield() = 0;
  // Requires the process lock held; publish exactly one runnable queue entry.
  virtual void make_runnable(Process &process) = 0;
  // Local timer interrupt, interrupts off; false suppresses an unnecessary
  // context switch. Existing scheduler implementations retain tick preemption.
  virtual bool timer_tick() { return true; }

protected:

  constexpr Scheduler() = default;
  ~Scheduler() = default;
};

// Management can publish a runnable task or suspend the current task while
// the scheduler retains ownership of queueing and context switches.
struct SchedulerRequests
{
  constexpr SchedulerRequests(Scheduler &receiver)
      : make_runnable(&receiver, +[](void *context, Process &process) {
          static_cast<Scheduler *>(context)->make_runnable(process);
        }),
        suspend(&receiver, +[](void *context) {
          static_cast<Scheduler *>(context)->suspend();
        })
  {
  }

  constexpr SchedulerRequests(xv::routes::BoundRequest<Process &> enqueue,
                              xv::routes::BoundRequest<> wait)
      : make_runnable(enqueue), suspend(wait)
  {
  }

  xv::routes::BoundRequest<Process &> make_runnable;
  xv::routes::BoundRequest<> suspend;
};

} // namespace xv::process
