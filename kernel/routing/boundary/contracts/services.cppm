module;
#include "kernel/io/ipc_types.h"
#include "kernel/io/driver_types.h"
#include "kernel/services/process/boundary/wait.h"
#include "kernel/routing/boundary/upper/kernel_work.h"
#include "kernel/services/process/boundary/status.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
#include "kernel/services/network/boundary/abi/socket.h"
#include "kernel/io/internet_socket.h"
#include "kernel/io/mqueue.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/core/support/system_accounting.h"

export module xv.kernel_services;

import xv.routes;
import xv.layer_bridge;
import xv.vm_types;
import xv.io;

export namespace xv::routes
{
#define XV_KERNEL_ROUTE(owner, direction, name, ...) \
  inline constinit xv::bridge::direction<__VA_ARGS__> name;
#include "kernel/routing/boundary/contracts/kernel_routes.inc"
#undef XV_KERNEL_ROUTE

inline int install_current_fd_from_lower(xv::fs::File *file, unsigned flags = 0,
                                         int minimum = 0, unsigned long *generation = nullptr)
{
  return fs_install_fd.from_lower(process_file_context.from_lower(), file, flags, minimum, generation);
}

inline bool close_current_fd_from_lower(int descriptor, unsigned long generation = 0)
{
  return fs_close_fd.from_lower(process_file_context.from_lower(), descriptor, generation);
}

inline xv::memory::AddressSpace &
process_memory()
{
  return process_current_address_space.send();
}

inline xv::memory::AddressSpace &
process_memory_from_lower()
{
  return process_current_address_space.from_lower();
}

template <bool FromLower = false>
class ScopedPollWait
{
  template <class Route, class... Arguments>
  static decltype(auto) call(const Route &route, Arguments &&...arguments)
  {
    if constexpr (FromLower)
      return route.from_lower(static_cast<Arguments &&>(arguments)...);
    else
      return route.send(static_cast<Arguments &&>(arguments)...);
  }

  // A pollable object registers while its condition lock is still held.
  // This adapter carries the handle across the file and endpoint routers.
  class Table final : public xv::sync::PollTable
  {
  public:
    explicit Table(xv::process::WaitHandle wait) : wait_(wait) {}
    void watch(void *channel) override { process_poll_watch.send(wait_, channel); }
    void watch_from_lower(void *channel) override { process_poll_watch.from_lower(wait_, channel); }

  private:
    xv::process::WaitHandle wait_;
  };

public:
  ScopedPollWait() : wait_(call(process_poll_open)), table_(wait_) {}
  ~ScopedPollWait()
  {
    if (wait_) call(process_poll_close, wait_);
  }
  ScopedPollWait(const ScopedPollWait &) = delete;
  ScopedPollWait &operator=(const ScopedPollWait &) = delete;

  void watch(void *channel)
  {
    if (wait_) call(process_poll_watch, wait_, channel);
  }

  void set_deadline(unsigned long deadline)
  {
    if (wait_) call(process_poll_deadline, wait_, deadline);
  }

  void sleep(bool interruptible = true)
  {
    if (wait_) call(process_poll_sleep, wait_, interruptible);
  }

  bool failed() const { return !wait_ || call(process_poll_failed, wait_); }
  xv::sync::PollTable *table() { return wait_ ? &table_ : nullptr; }

private:
  xv::process::WaitHandle wait_;
  Table table_;
};
}
