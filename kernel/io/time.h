#pragma once

struct timespec
{
  long tv_sec;
  long tv_nsec;
};

struct timeval
{
  long tv_sec;
  long tv_usec;
};

#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
