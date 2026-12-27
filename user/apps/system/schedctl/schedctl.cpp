#include "application.h"
#include "kernel/io/scheduler.h"
#include "user/runtime/user.h"
#include "user/runtime/ui.h"

namespace
{
const char *name(unsigned kind) {
  switch (kind)
  {
  case XV_SCHED_CFS: return "cfs";
  case XV_SCHED_MLFQ: return "mlfq";
  case XV_SCHED_ROUND_ROBIN: return "round-robin";
  default: return "unknown";
  }
}

bool
parse_policy(const char *text, unsigned &policy)
{
  if (!strcmp(text, "cfs") || !strcmp(text, "fair"))
    policy = XV_SCHED_CFS;
  else if (!strcmp(text, "mlfq"))
    policy = XV_SCHED_MLFQ;
  else if (!strcmp(text, "round-robin"))
    policy = XV_SCHED_ROUND_ROBIN;
  else
    return false;
  return true;
}

bool
number(const char *text, unsigned &value)
{
  value = 0;
  if (!*text)
    return false;
  for (; *text; ++text)
  {
    auto digit = unsigned(*text - '0');
    if (digit > 9 || value > (0x7fffffffU - digit) / 10)
      return false;
    value = value * 10 + digit;
  }
  return true;
}

int
usage(int result)
{
  printf("Usage: schedctl [show|cfs|mlfq|round-robin]\n"
         "       schedctl install NAME POLICY QUANTUM_TICKS\n"
         "       schedctl use ID | remove ID\n");
  return result;
}
}

extern "C" int
app_main(int argc, char **argv) {
  unsigned kind = XV_SCHED_CFS;
  unsigned operation = XV_SCHED_SET;
  void *data = nullptr;
  xv_scheduler_profile profile{};
  bool show = argc == 1 || (argc == 2 && !strcmp(argv[1], "show"));
  if (!show)
  {
    if (argc == 2 && !strcmp(argv[1], "--help"))
      return usage(0);
    if (argc == 5 && !strcmp(argv[1], "install") &&
        strlen(argv[2]) < sizeof(profile.name) && parse_policy(argv[3], profile.policy) &&
        number(argv[4], profile.quantum_ticks))
    {
      strcpy(profile.name, argv[2]);
      operation = XV_SCHED_INSTALL;
      kind = 0;
      data = &profile;
    }
    else if (argc == 3 && (!strcmp(argv[1], "use") || !strcmp(argv[1], "remove")) &&
             number(argv[2], kind))
      operation = !strcmp(argv[1], "use") ? XV_SCHED_USE_PROFILE : XV_SCHED_REMOVE_PROFILE;
    else if (argc != 2 || !parse_policy(argv[1], kind))
      return usage(1);

    int result = schedctl(operation, kind, data);
    if (result < 0)
    {
      ui::error(errno == EPERM ? "schedctl: root required\n" : "schedctl: policy operation failed\n");
      return 1;
    }
    if (operation == XV_SCHED_INSTALL)
    {
      printf("Scheduler profile ID: %d\n", result);
      return 0;
    }
    if (operation == XV_SCHED_REMOVE_PROFILE)
      return 0;
  }
  xv_scheduler_status status{};
  if (schedctl(XV_SCHED_GET, 0, &status) < 0)
  {
    ui::error("schedctl: status unavailable\n");
    return 1;
  }
  ui::heading("SCHEDULER\n");
  printf("Policy:    %s\nChanges:   %lu\nReady:     %lu\nRunning:   %lu\n",
         name(status.policy), status.changes, status.ready, status.running);
  return 0;
}
