module;
#include "kernel/io/characters.h"
#include "kernel/io/plugins.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/scheduler.h"
#include "kernel/io/scheduler_task.h"
#include "kernel/services/scheduler/shared/task.h"
#include "kernel/services/scheduler/shared/scheduling_policy.h"
#include "kernel/core/support/param.h"

module xv.scheduler;

import :policies_api;
import :scheduler_runtime;
import xv.runtime;
import xv.print;
import xv.memory_routes;
import xv.plugin_routes;
import xv.routes;
import xv.sync;

namespace xv::scheduler
{
namespace
{
using SchedulerKind = xv::scheduling::Kind;
constinit RoundRobinPolicy round_robin_ready;
constinit CfsPolicy cfs_ready;
constinit MlfqPolicy feedback_ready;
constinit SchedulerRuntime active_scheduler(cfs_ready);
int scheduler_initialized = 0;
constinit xv::sync::SpinLock scheduler_plugins_lock;
struct Policy
{
  SchedulerKind kind;
  const char *name;
  ReadyQueue *queue;
  xv::plugins::Handle plugin = 0;
  unsigned quantum_ticks = 1;
};
constinit Policy policies[]{
    {SchedulerKind::Cfs, "cfs", &cfs_ready},
    {SchedulerKind::RoundRobin, "round-robin", &round_robin_ready},
    {SchedulerKind::Feedback, "mlfq", &feedback_ready}};
struct Profile
{
  unsigned id = 0;
  xv::characters::Handle name = nullptr;
  Policy policy{};
};
constinit Profile profiles[8]{};
unsigned next_profile = XV_SCHED_MLFQ;
Policy *selected_policy = nullptr;

Profile *
find_profile(unsigned id)
{
  if (id)
    for (auto &profile : profiles)
      if (profile.id == id)
        return &profile;
  return nullptr;
}

bool
activate_policy(Policy &policy)
{
  if (&policy == selected_policy)
    return true;
  auto operation = xv::routes::plugins_begin.send(policy.plugin, nullptr, 0);
  if (!operation)
    return false;
  bool changed = active_scheduler.change_policy(policy.kind, policy.quantum_ticks);
  xv::routes::plugins_complete.send(operation, changed);
  if (changed)
  {
    xv::routes::plugins_deactivate.send(selected_policy->plugin);
    selected_policy = &policy;
  }
  return changed;
}

Policy *
find_policy(SchedulerKind kind)
{
  for (auto &policy : policies)
    if (policy.kind == kind)
      return &policy;
  return nullptr;
}

bool
change_scheduler(SchedulerKind kind) {
  if (__atomic_load_n(&scheduler_initialized, __ATOMIC_ACQUIRE) != 2)
    return false;
  xv::sync::ScopedLock guard(scheduler_plugins_lock);
  auto *policy = find_policy(kind);
  return policy && activate_policy(*policy);
}

int
install_scheduler_profile(const xv_scheduler_profile &request)
{
  if (request.size != sizeof(request) || request.version != XV_SCHED_PROFILE_VERSION ||
      request.policy > XV_SCHED_MLFQ || !request.quantum_ticks ||
      request.quantum_ticks > 20 || !request.name[0] || request.name[31])
    return -EINVAL;
  for (const char *c = request.name; *c; ++c)
    if (!((*c >= 'a' && *c <= 'z') || (*c >= '0' && *c <= '9') || *c == '-' || *c == '_'))
      return -EINVAL;

  xv::characters::Handle label;
  if (xv::routes::characters_copy_bytes.send(request.name, sizeof(request.name), label)
      != xv::characters::Status::Ok)
    return -ENOMEM;
  const int result = [&] {
    xv::sync::ScopedLock guard(scheduler_plugins_lock);
    for (const auto &policy : policies)
      if (!xv::runtime::compare_text(policy.name, request.name, sizeof(request.name)))
        return -EEXIST;
    Profile *free = nullptr;
    for (auto &profile : profiles)
    {
      if (profile.id && !xv::runtime::compare_text(xv::routes::characters_view.send(profile.name, 0).data,
                                                  request.name, sizeof(request.name)))
        return -EEXIST;
      if (!profile.id && !free)
        free = &profile;
    }
    if (!free || next_profile == 0x7fffffffU)
      return -ENOSPC;
    auto plugin = xv::routes::plugins_add.send("scheduler", request.name, request.version,
                                             xv::plugins::Phase::Runtime);
    if (!plugin)
      return -ENOSPC;
    free->name = label;
    auto kind = static_cast<SchedulerKind>(request.policy);
    free->policy = {kind, xv::routes::characters_view.send(label, 0).data, nullptr, plugin, request.quantum_ticks};
    free->id = ++next_profile;
    return static_cast<int>(free->id);
  }();
  if (result < 0)
    xv::routes::characters_release.send(label);
  return result;
}

int
use_scheduler_profile(unsigned id)
{
  xv::sync::ScopedLock guard(scheduler_plugins_lock);
  auto *profile = find_profile(id);
  return !profile ? -ENOENT : activate_policy(profile->policy) ? 0 : -EBUSY;
}

int
remove_scheduler_profile(unsigned id)
{
  xv::sync::ScopedLock guard(scheduler_plugins_lock);
  auto *profile = find_profile(id);
  if (!profile)
    return -ENOENT;
  if (&profile->policy == selected_policy)
    return -EBUSY;
  xv::routes::plugins_remove.send(profile->policy.plugin);
  xv::routes::characters_release.send(profile->name);
  *profile = {};
  return 0;
}

void
scheduler_snapshot(unsigned &kind, unsigned long &changes,
                   unsigned long &waiting, unsigned long &running) {
  active_scheduler.snapshot(kind, changes, waiting, running);
}

bool initialize_policy(SchedulerKind kind)
{
  auto *policy = find_policy(kind);
  if (!policy)
    return false;
  int expected = 0;
  if (!__atomic_compare_exchange_n(&scheduler_initialized, &expected, 1, false,
                                   __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
  {
    return false;
  }
  scheduler_plugins_lock.init("scheduler plugins");
  for (auto &candidate : policies)
  {
    candidate.plugin = xv::routes::plugins_add.send("scheduler", candidate.name, 1,
                                       xv::plugins::Phase::Builtin);
    if (!candidate.plugin)
      xv::print::panic("scheduler: plugin registry full");
  }
  selected_policy = policy;
  auto operation = xv::routes::plugins_begin.send(policy->plugin, nullptr, 0);
  active_scheduler.select(*policy->queue);
  policy->queue->initialize();
  xv::print::printk("scheduler: %s\n", active_scheduler.name());
  xv::routes::plugins_complete.send(operation, true);
  __atomic_store_n(&scheduler_initialized, 2, __ATOMIC_RELEASE);
  return true;
}

} // namespace

void wire_routes()
{
  using namespace xv::routes;
  scheduler_initialize.bind(initialize);
  scheduler_tick.bind([] { return active_scheduler.timer_tick(); });
  scheduler_wake_epoch.bind([] { return active_scheduler.wake_epoch(); });
  scheduler_enter.bind([] { active_scheduler.run(); });
  scheduler_runnable.bind([](xv::scheduling::Task &task, bool waking) {
    active_scheduler.make_runnable(task, waking);
  });

  scheduler_create_task.bind([](xv::scheduling::Execution owner) -> xv::scheduling::Task * {
    auto *storage = memory_allocate_object.send(xv::scheduling::task_bytes(),
                                                xv::scheduling::task_alignment());
    return storage ? xv::scheduling::construct_task(storage, owner) : nullptr;
  });
  scheduler_destroy_task.bind([](xv::scheduling::Task &task) {
    if (__atomic_load_n(&task.queued, __ATOMIC_ACQUIRE))
      xv::print::panic("scheduler: destroying a queued task");
    release_task_reference(task);
  });
  scheduler_task_retirable.bind([](const xv::scheduling::Task &task) {
    return !__atomic_load_n(&task.queued, __ATOMIC_ACQUIRE);
  });
  scheduler_pin_task.bind(xv::scheduling::set_task_affinity);

  scheduler_select.bind([](unsigned kind) {
    return change_scheduler(static_cast<SchedulerKind>(kind));
  });
  scheduler_status.bind(scheduler_snapshot);
  scheduler_install.bind(install_scheduler_profile);
  scheduler_profile.bind([](unsigned command, unsigned id) {
    return command == XV_SCHED_USE_PROFILE ? use_scheduler_profile(id) : remove_scheduler_profile(id);
  });
}

void initialize()
{
  if (!initialize_policy(static_cast<SchedulerKind>(XV_DEFAULT_SCHEDULER)))
    xv::print::panic("scheduler: invalid or repeated initialization");
}
} // namespace xv::scheduler
