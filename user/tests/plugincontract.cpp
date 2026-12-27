#include "kernel/io/plugins.h"
#include "kernel/io/posix_errno.h"
#include "kernel/io/sys_extensions.h"
#include "kernel/io/scheduler.h"
#include "kernel/lower/syscalls/boundary/syscall.h"
#include "kernel/services/process/boundary/wait_status.h"
#include "user/runtime/user.h"

namespace
{
void
check(bool condition, const char *message)
{
  if (!condition)
  {
    fprintf(2, "plugincontract: %s\n", message);
    exit(1);
  }
}

void
join(int pid)
{
  int status = 0;
  check(waitpid(pid, &status, 0) == pid && WIFEXITED(status) && !WEXITSTATUS(status),
        "child failed");
}

bool
active(const char *type, const char *name = nullptr)
{
  xv::plugins::Info entry{};
  for (unsigned i = 0; pluginctl(xv::plugins::Query, i, &entry) == 1; ++i)
    if (!strcmp(type, entry.type) && (!name || !strcmp(name, entry.name)) &&
        entry.state == xv::plugins::State::Active)
      return true;
  return false;
}

void
serve(int fd, unsigned number, bool invalid)
{
  xv::sysext::Request request;
  check(read(fd, &request, sizeof(request)) == sizeof(request), "read extension request");
  check(request.version == xv::sysext::Version && request.number == number,
        "extension request version and number");
  xv::sysext::Response reply{.id = request.id + unsigned(invalid),
                             .result = static_cast<long>(request.arguments[0] +
                                                         request.arguments[5] + request.uid)};
  check(write(fd, &reply, sizeof(reply)) == sizeof(reply), "write extension result");
  close(fd);
  exit(0);
}
} // namespace

extern "C" int
main()
{
  using namespace xv::sysext;
  check(active("boot", "root-storage") && active("hardware") &&
            active("device-binding") && active("filesystem") && active("scheduler"),
        "boot dependency, bindings, filesystem and scheduler are active");

  xv_scheduler_status status{};
  check(schedctl(XV_SCHED_GET, 0, &status) == 0, "query scheduler");
  unsigned next = status.policy == XV_SCHED_MLFQ ? unsigned(XV_SCHED_CFS) : unsigned(XV_SCHED_MLFQ);
  check(schedctl(XV_SCHED_SET, next, nullptr) == 0 &&
            active("scheduler", next == XV_SCHED_MLFQ ? "mlfq" : "cfs"),
        "scheduler activation is visible");
  xv_scheduler_profile profile{.policy = XV_SCHED_ROUND_ROBIN,
                               .quantum_ticks = 2, .name = "slow-rr"};
  int profile_id = schedctl(XV_SCHED_INSTALL, 0, &profile);
  check(profile_id > XV_SCHED_MLFQ && !active("scheduler", profile.name),
        "install runtime scheduler profile");
  check(schedctl(XV_SCHED_USE_PROFILE, profile_id, nullptr) == 0 &&
            active("scheduler", profile.name),
        "activate runtime scheduler profile");
  check(schedctl(XV_SCHED_REMOVE_PROFILE, profile_id, nullptr) < 0 && errno == EBUSY,
        "reject removal of active scheduler profile");
  check(schedctl(XV_SCHED_SET, status.policy, nullptr) == 0, "restore scheduler");
  check(schedctl(XV_SCHED_REMOVE_PROFILE, profile_id, nullptr) == 0 &&
            !active("scheduler", profile.name),
        "remove inactive scheduler profile");

  check(active("syscall", "mmap") && active("syscall", "getpid") &&
            active("syscall", "sysexctl"), "boot syscall plugins are active");
  check(sysexctl(Bind, SYS_getpid, Version) == -EINVAL &&
            sysexcall(SYS_getpid, 0, 0, 0, 0, 0, 0) == getpid(),
        "boot syscall binding cannot be replaced by a runtime extension");
  check(sysexcall(First, 0, 0, 0, 0, 0, 0) == -ENOSYS, "unregistered extension");
  int fd = sysexctl(Bind, First, Version);
  check(fd >= 0 && active("syscall", "4096"), "register extension");
  check(sysexctl(Bind, First, Version) == -EADDRINUSE, "reject duplicate extension");
  int server = fork();
  check(server >= 0, "fork server");
  if (!server)
    serve(fd, First, false);
  close(fd);
  int client = fork();
  check(client >= 0, "fork client");
  if (!client)
  {
    check(setuid(123) == 0, "ordinary client credentials");
    check(sysexctl(Bind, First + 1, Version) == -EPERM, "binding requires administrator");
    check(sysexcall(First, 5, 0, 0, 0, 0, 17) == 145, "extension returns to original caller");
    exit(0);
  }
  join(client);
  join(server);
  check(sysexctl(Unbind, First, Version) == 0 && !active("syscall", "4096"),
        "unbind extension");
  check(sysexcall(First, 0, 0, 0, 0, 0, 0) == -ENOSYS, "unbound extension");

  fd = sysexctl(Bind, First, Version);
  check(fd >= 0, "rebind extension");
  server = fork();
  check(server >= 0, "fork malformed server");
  if (!server)
    serve(fd, First, true);
  close(fd);
  check(sysexcall(First, 0, 0, 0, 0, 0, 0) == -EIO, "reject stale response");
  join(server);
  check(!active("syscall", "4096"), "retire broken service");
  check(sysexcall(First, 0, 0, 0, 0, 0, 0) == -ENOSYS, "retired extension leaves no dispatch entry");

  unsigned long after = 0;
  xv::plugins::Event event{};
  bool observed = false;
  while (pluginctl(xv::plugins::ReadEvent, after, &event) == 1)
  {
    check(event.sequence > after, "event cursor is monotonic");
    after = event.sequence;
    if (!strcmp(event.plugin.type, "syscall") && event.type == xv::plugins::EventType::Removed)
      observed = true;
  }
  check(observed, "published extension removal");
  printf("PLUGIN CONTRACT PASS\n");
  return 0;
}
