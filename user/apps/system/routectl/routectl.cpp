#include "kernel/io/route_status.h"
#include "user/runtime/user.h"

namespace
{
using xv::route_status::Info;
using xv::route_status::Kind;

void show(const Info &info)
{
  const bool upward = info.kind == Kind::Upward || info.kind == Kind::UpwardNotification;
  const bool bridged = upward || info.kind == Kind::Downward;
  const bool notification = info.kind == Kind::Notification || info.kind == Kind::UpwardNotification;
  const char *flow = upward ? "lower>upper" : bridged ? "upper>lower" : "upper";
  printf("%-33s %-10s %-12s %-12s %-5u ", info.name, info.receiver,
         notification ? "notification" : "request", flow, info.upper);
  if (bridged)
    printf("%-5u ", info.lower);
  else
    printf("%-5s ", "-");
  printf("%s\n", !info.upper || (bridged && !info.lower) ? "waiting" : "ready");
}
}

extern "C" int main(int argc, char **argv)
{
  const bool list = argc <= 1 || (argc <= 3 && !strcmp(argv[1], "list"));
  const bool one = argc == 3 && !strcmp(argv[1], "show");
  if (!list && !one)
  {
    fprintf(2, "usage: routectl [list [receiver]|show route]\n");
    return 1;
  }

  const char *filter = argc == 3 ? argv[2] : nullptr;
  bool shown = false;
  for (unsigned index = 0; ; ++index)
  {
    Info info{};
    const int result = routeinfo(index, &info);
    if (result < 0)
    {
      fprintf(2, "routectl: route query failed (%d)\n", result);
      return 1;
    }
    if (!result)
      break;
    if (filter && strcmp(filter, one ? info.name : info.receiver))
      continue;
    if (!shown)
      printf("%-33s %-10s %-12s %-12s %-5s %-5s STATE\n",
             "ROUTE", "RECEIVER", "TYPE", "FLOW", "UPPER", "LOWER");
    show(info);
    shown = true;
    if (one)
      return 0;
  }

  if (filter && !shown)
  {
    fprintf(2, "routectl: no matching %s: %s\n", one ? "route" : "receiver", filter);
    return 1;
  }
  return 0;
}
