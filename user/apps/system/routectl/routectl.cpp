#include "kernel/io/route_status.h"
#include "user/runtime/user.h"

namespace
{
using namespace xv::route_status;

void show(const PathInfo &row, bool paths)
{
  const auto &info = row.route;
  if (paths)
    printf("%-40s ", row.path);
  printf("%-33s %-10s %-12s %-8u %s\n", info.name, info.receiver,
         info.kind == Kind::Notification ? "notification" : "request",
         info.handlers, info.handlers ? "ready" : "waiting");
}

int show_dependencies(unsigned index, const PathInfo &row)
{
  printf("%s (%s) requires\n", row.path, row.route.receiver);
  for (unsigned ordinal = 0; ; ++ordinal)
  {
    PathInfo dependency{};
    const int result = routeinfo(PathQuery | DependencyQuery | (ordinal << IndexBits) | index, &dependency);
    if (result < 0)
      return result;
    if (!result)
    {
      if (!ordinal)
        printf("(none)\n");
      return 0;
    }
    printf("%s\n", dependency.path);
  }
}

bool contains_path(const char *mount, const char *path)
{
  if (mount[0] == '/' && !mount[1])
    return path[0] == '/';
  while (*mount && *mount == *path)
  {
    ++mount;
    ++path;
  }
  return !*mount && (!*path || *path == '/');
}
}

extern "C" int main(int argc, char **argv)
{
  const bool list = argc <= 1 || (argc <= 3 && !strcmp(argv[1], "list"));
  const bool paths = argc >= 2 && argc <= 3 && !strcmp(argv[1], "paths");
  const bool one = argc == 3 && !strcmp(argv[1], "show");
  const bool deps = argc == 3 && !strcmp(argv[1], "deps");
  if (!list && !paths && !one && !deps)
  {
    fprintf(2, "usage: routectl [list [receiver]|paths [mount]|show <route>|deps <route>]\n");
    return 1;
  }

  const char *filter = argc == 3 ? argv[2] : nullptr;
  const bool by_path = filter && filter[0] == '/';
  bool shown = false;
  for (unsigned index = 0; ; ++index)
  {
    PathInfo row{};
    const int result = routeinfo(PathQuery | index, &row);
    if (result < 0)
    {
      fprintf(2, "routectl: route query failed (%d)\n", result);
      return 1;
    }
    if (!result)
      break;
    if (filter)
    {
      if (paths)
      {
        if (!(by_path ? contains_path(filter, row.path) : !strcmp(filter, row.route.receiver)))
          continue;
      }
      else if (strcmp(filter, one || deps ? (by_path ? row.path : row.route.name) : row.route.receiver))
        continue;
    }
    if (deps)
      return show_dependencies(index, row) < 0 ? 1 : 0;
    if (!shown)
    {
      if (paths || by_path)
        printf("%-40s ", "PATH");
      printf("%-33s %-10s %-12s %-8s STATE\n", "ROUTE", "RECEIVER", "TYPE", "HANDLERS");
    }
    show(row, paths || by_path);
    shown = true;
    if (one)
      return 0;
  }

  if (filter && !shown)
  {
    fprintf(2, "routectl: no matching %s: %s\n", one || deps ? "route" : paths ? "mount" : "receiver",
            filter);
    return 1;
  }
  return 0;
}
