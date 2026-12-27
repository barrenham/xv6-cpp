#pragma once

namespace xv::syscall
{
enum PluginFlags : unsigned
{
  RestartOnStop = 1,
  RestartOnSignal = 2,
  ResumeSignalSuspend = 4,
};
inline constexpr unsigned PluginFlagMask = RestartOnStop | RestartOnSignal | ResumeSignalSuspend;
}
