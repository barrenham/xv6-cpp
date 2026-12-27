module;
#include "kernel/routing/internal/member_receiver.h"
#include "kernel/services/process/boundary/wait.h"

module xv.process:manager.internal.assembly;
import :arch;
import :lifecycle;
import :poll_wait;
import :scheduler_requests;
import xv.routes;

import :manager.internal.coordinator;
import :manager;
import :manager.storage.paged;
import :manager.wait;

namespace xv::process
{
namespace
{
constinit PagedProcessStore store;
constexpr SchedulerRequests scheduler_requests{
    {nullptr, +[](void *, Process &process) { make_execution_runnable(process); }},
    {nullptr, +[](void *) { suspend_execution(); }}};
constinit WaitChannels waits(scheduler_requests);
constinit ProcessGroups groups;

constinit ProcessManager process_manager(store, scheduler_requests, waits, groups);

ProcessManager &manager_instance()
{
  return process_manager;
}

void bind_lifecycle_services()
{
#define XV_PROCESS_ROUTE(name, signature) \
  internal::name.bind(xv::routes::member_receiver<&ProcessManager::name, &manager_instance>);
#include "kernel/services/process/modules/manager/internal/routes.inc"
#undef XV_PROCESS_ROUTE
  internal::wake_one.bind([](void *channel) { waits.wake(channel, true); });
  internal::create_poll_wait.bind([] { return PollWait(*current(), waits); });
  internal::expire_timers.bind([](unsigned long milliseconds) { waits.expire_timers(milliseconds); });
  internal::next_timer.bind([] { return waits.next_timer(); });
}
} // namespace

void internal::wire_poll_routes()
{
  using namespace xv::routes;
  process_poll_open.bind([] {
    return WaitHandle{PollWait::open(*current(), waits)};
  });
  process_poll_close.bind([](WaitHandle handle) {
    PollWait::close(*static_cast<PollWait *>(handle.token));
  });
  process_poll_watch.bind([](WaitHandle handle, void *channel) {
    static_cast<PollWait *>(handle.token)->watch(channel);
  });
  process_poll_deadline.bind([](WaitHandle handle, unsigned long deadline) {
    static_cast<PollWait *>(handle.token)->set_deadline(deadline);
  });
  process_poll_sleep.bind([](WaitHandle handle, bool interruptible) {
    static_cast<PollWait *>(handle.token)->sleep(interruptible);
  });
  process_poll_failed.bind([](WaitHandle handle) {
    return static_cast<PollWait *>(handle.token)->failed();
  });
}

WaitChannels &wait_channels()
{
  return waits;
}

void initialize()
{
  groups.initialize();
  store.initialize();
  waits.initialize();
  process_manager.initialize();
  bind_lifecycle_services();
}

} // namespace xv::process
