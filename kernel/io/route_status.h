#pragma once

namespace xv::route_status
{
enum class Kind : unsigned
{
  Request,
  Notification,
  Upward,
  Downward,
  UpwardNotification,
};

struct Info
{
  char name[48];
  char receiver[16];
  Kind kind;
  unsigned upper;
  unsigned lower;
};
}

// Returns 1 for a row, 0 at the end, or a negative errno.
extern "C" int routeinfo(unsigned index, xv::route_status::Info *info);
