#include "kernel/io/sandbox.h"
#include "user/runtime/user.h"

namespace
{
using namespace xv::sandbox_abi;

bool parse_denials(const char *text, Denials &rules)
{
  for (;;)
  {
    if (*text < '0' || *text > '9')
      return false;
    unsigned number = 0;
    do
    {
      number = number * 10 + unsigned(*text++ - '0');
      if (number >= SyscallLimit)
        return false;
    } while (*text >= '0' && *text <= '9');
    if (!number)
      return false;
    rules.add(number);

    if (!*text)
      return true;
    if (*text++ != ',')
      return false;
  }
}

int show()
{
  Info info;
  const int result = sandboxctl(Get, &info);
  if (result < 0)
  {
    fprintf(2, "sandboxctl: query failed (%d)\n", result);
    return 1;
  }
  if (info.id == Base)
    printf("base\n");
  else
  {
    printf("sandbox %lu\n", info.id);
    for (unsigned number = 0; number < SyscallLimit; ++number)
      if (info.denied.contains(number))
        printf("deny %u\n", number);
  }
  return 0;
}
}

extern "C" int main(int argc, char **argv)
{
  if (argc == 1 || (argc == 2 && !strcmp(argv[1], "show")))
    return show();
  if (argc >= 4 && !strcmp(argv[1], "run"))
  {
    Denials rules;
    if (!parse_denials(argv[2], rules))
    {
      fprintf(2, "sandboxctl: invalid syscall list\n");
      return 1;
    }
    const int result = sandboxctl(Restrict, &rules);
    if (result < 0)
    {
      fprintf(2, "sandboxctl: restrict failed (%d)\n", result);
      return 1;
    }
    const int error = execvp(argv[3], argv + 3);
    fprintf(2, "sandboxctl: exec %s failed (%d)\n", argv[3], error);
    return 1;
  }
  fprintf(2, "usage: sandboxctl show | sandboxctl run SYSCALL[,SYSCALL...] COMMAND [ARGS...]\n");
  return 1;
}
