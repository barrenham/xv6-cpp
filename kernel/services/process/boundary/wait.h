#pragma once

namespace xv::process
{
struct WaitHandle
{
  void *token = nullptr;
  explicit constexpr operator bool() const { return token != nullptr; }
};
}
