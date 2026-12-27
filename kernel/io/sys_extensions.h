#pragma once

namespace xv::sysext
{
inline constexpr unsigned Version = 1;
inline constexpr unsigned First = 4096;
inline constexpr unsigned Count = 16;
inline constexpr unsigned Bind = 0;
inline constexpr unsigned Unbind = 1;

struct Request
{
  unsigned version = Version;
  unsigned number = 0;
  unsigned pid = 0, uid = 0;
  unsigned long id = 0;
  unsigned long arguments[6]{};
};

struct Response
{
  unsigned version = Version;
  unsigned reserved = 0;
  unsigned long id = 0;
  long result = 0;
};
} // namespace xv::sysext
