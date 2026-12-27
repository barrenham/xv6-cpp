#include "kernel/io/plugins.h"
#include "user/runtime/user.h"

namespace
{
using namespace xv::plugins;

const char *
phase_name(Phase phase)
{
  switch (phase)
  {
  case Phase::Builtin: return "builtin";
  case Phase::BootArchive: return "boot";
  case Phase::Runtime: return "runtime";
  }
  return "?";
}

const char *
state_name(State state)
{
  switch (state)
  {
  case State::Registered: return "registered";
  case State::Activating: return "activating";
  case State::Active: return "active";
  case State::Failed: return "failed";
  }
  return "?";
}

void
show(const Info &info)
{
  printf("%lu %s:%s v%d %s %s\n", info.handle, info.type, info.name, info.version,
         phase_name(info.phase), state_name(info.state));
}
}

extern "C" int
main(int argc, char **argv)
{
  if (argc == 1 || (argc == 2 && !strcmp(argv[1], "list")))
  {
    xv::plugins::Info info{};
    int result = 0;
    for (unsigned i = 0; (result = pluginctl(xv::plugins::Query, i, &info)) > 0; ++i)
      show(info);
    return result < 0;
  }
  if (argc == 2 && !strcmp(argv[1], "events"))
  {
    xv::plugins::Event event{};
    unsigned long after = 0;
    int result = 0;
    while ((result = pluginctl(xv::plugins::ReadEvent, after, &event)) > 0)
    {
      if (event.lost)
        printf("lost %lu events\n", event.lost);
      const char *type = event.type == xv::plugins::EventType::Registered ? "registered" :
                         event.type == xv::plugins::EventType::Removed ? "removed" : "changed";
      printf("%lu %s ", event.sequence, type);
      show(event.plugin);
      after = event.sequence;
    }
    return result < 0;
  }
  fprintf(2, "usage: pluginctl [list|events]\n");
  return 1;
}
