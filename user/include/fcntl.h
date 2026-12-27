#pragma once
#include <sys/types.h>
#include "kernel/services/filesystem/boundary/abi/fcntl.h"

#ifdef __cplusplus
extern "C"
{
#endif
  int fcntl(int, int, ...);

#ifdef __cplusplus
}
#endif
