#include "kernel/core/support/types.h"
#include "kernel/core/support/param.h"
#include "user/fs/backends/xv6/format.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "kernel/services/filesystem/boundary/abi/fcntl.h"
#include "user/runtime/user.h"
#include "user/runtime/directory.h"

static bool same_directory(const struct stat &left, const struct stat &right)
{
  return left.dev == right.dev && left.ino == right.ino;
}

extern "C" char *getcwd(char *output, unsigned capacity)
{
  if (!output || capacity < 2)
  {
    return nullptr;
  }
  static char ancestor[MAXPATH] = ".";
  ancestor[0]='.';ancestor[1]=0;
  unsigned length = 1, used = 0;
  output[0] = 0;
  struct stat current, root;
  if (stat(".", &current) < 0 || stat("/", &root) < 0)
  {
    return nullptr;
  }
  while (!same_directory(current, root))
  {
    if (length + 3 + 1 > sizeof(ancestor))
    {
      return nullptr;
    }
    strcpy(ancestor + length, "/..");
    length += 3;
    struct stat parent;
    int fd = open(ancestor, O_RDONLY);
    if (fd < 0)
    {
      return nullptr;
    }
    if (fstat(fd, &parent) < 0 || same_directory(current, parent))
    {
      close(fd);
      return nullptr;
    }
    bool found = false;
    DirectoryReader reader(fd);const linux_dirent64 *entry;
    while (reader.next(entry)==1)
    {
      const char *name=entry->d_name;
      if (!strcmp(name, ".") || !strcmp(name, ".."))
      {
        continue;
      }
      unsigned name_size=strlen(name);if(length+1+name_size+1>sizeof(ancestor))continue;
      ancestor[length] = '/';
      strcpy(ancestor + length + 1, name);
      struct stat candidate;
      if (lstat(ancestor, &candidate) < 0 || !same_directory(candidate, current))
      {
        continue;
      }
      unsigned size = strlen(name);
      if (used + size + 1 >= capacity)
      {
        break;
      }
      memmove(output + size + 1, output, used + 1);
      output[0] = '/';
      memmove(output + 1, name, size);
      used += size + 1;
      found = true;
      break;
    }
    close(fd);
    ancestor[length] = 0;
    if (!found)
    {
      return nullptr;
    }
    current = parent;
  }
  if (!used)
  {
    strcpy(output, "/");
  }
  return output;
}
