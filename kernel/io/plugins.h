#pragma once

namespace xv::plugins
{
using Handle = unsigned long;
struct Operation
{
  Handle plugin = 0;
  unsigned long token = 0;
  explicit constexpr operator bool() const { return token != 0; }
};

enum class Phase : unsigned { Builtin, BootArchive, Runtime };
enum class State : unsigned { Registered, Activating, Active, Failed };
enum class EventType : unsigned { Registered, Changed, Removed };

struct Info
{
  Handle handle = 0;
  unsigned version = 0;
  Phase phase{};
  State state{};
  unsigned reserved = 0;
  char type[24]{};
  char name[32]{};
};

struct Event
{
  unsigned long sequence = 0, lost = 0;
  EventType type{};
  unsigned reserved = 0;
  Info plugin{};
};

inline constexpr unsigned Query = 0;
inline constexpr unsigned ReadEvent = 1;
} // namespace xv::plugins
