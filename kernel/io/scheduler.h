#pragma once

#define XV_SCHED_GET 0U
#define XV_SCHED_SET 1U
#define XV_SCHED_INSTALL 2U
#define XV_SCHED_USE_PROFILE 3U
#define XV_SCHED_REMOVE_PROFILE 4U
#define XV_SCHED_PROFILE_VERSION 1U
#define XV_SCHED_CFS 0U
#define XV_SCHED_ROUND_ROBIN 1U
#define XV_SCHED_MLFQ 2U

struct xv_scheduler_status
{
  unsigned size, policy;
  unsigned long changes, ready, running;
};

struct xv_scheduler_profile
{
  unsigned size = sizeof(xv_scheduler_profile);
  unsigned version = XV_SCHED_PROFILE_VERSION;
  unsigned policy = XV_SCHED_CFS;
  unsigned quantum_ticks = 1;
  char name[32]{};
};
