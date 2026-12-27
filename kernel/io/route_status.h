#pragma once

namespace xv::route_status
{
enum class Kind : unsigned
{
  Request,
  Notification,
};

struct Info
{
  char name[48];
  char receiver[16];
  Kind kind;
  unsigned handlers;
  unsigned reserved;
};

// The extended query uses the same syscall while preserving the original row ABI.
inline constexpr unsigned PathQuery = 1U << 30;
inline constexpr unsigned DependencyQuery = 1U << 29;
inline constexpr unsigned QueryFlags = PathQuery | DependencyQuery;
inline constexpr unsigned IndexBits = 16;
inline constexpr unsigned IndexMask = (1U << IndexBits) - 1;

struct PathInfo
{
  Info route;
  char path[96];
};

struct Description
{
  const char *chinese = nullptr;
  const char *english = nullptr;
};

struct Fault
{
  const char *consumer = nullptr;
  const char *missing = nullptr;
  const char *message = nullptr;
};
}

// Returns 1 for a row, 0 at the end, or a negative errno.
extern "C" int routeinfo(unsigned index, void *info);
