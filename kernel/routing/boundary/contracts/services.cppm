module;
#include "kernel/io/ipc_types.h"
#include "kernel/io/driver_types.h"
#include "kernel/services/process/boundary/wait.h"
#include "kernel/routing/boundary/kernel_work.h"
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
import xv.vm_types;
import xv.io;

export namespace xv::routes
{
#define XV_KERNEL_ROUTE(owner, kind, name, ...) \
  inline constexpr auto &name = route_at<service_path("/" #owner, #owner, #name), kind<__VA_ARGS__>>;
#include "kernel/routing/boundary/contracts/kernel_routes.inc"
#undef XV_KERNEL_ROUTE

inline int install_current_fd(xv::fs::File *file, unsigned flags = 0,
                                         int minimum = 0, unsigned long *generation = nullptr)
{
  return fs_install_fd.send(process_file_context.send(), file, flags, minimum, generation);
}

inline bool close_current_fd(int descriptor, unsigned long generation = 0)
{
  return fs_close_fd.send(process_file_context.send(), descriptor, generation);
}

inline xv::memory::AddressSpace &
process_memory()
{
  return process_current_address_space.send();
}

class ScopedPollWait
{
  // A pollable object registers while its condition lock is still held.
  // This adapter carries the handle across the file and endpoint routers.
  class Table final : public xv::sync::PollTable
  {
  public:
    explicit Table(xv::process::WaitHandle wait) : wait_(wait) {}
    void watch(void *channel) override { process_poll_watch.send(wait_, channel); }

  private:
    xv::process::WaitHandle wait_;
  };

public:
  ScopedPollWait() : wait_(process_poll_open.send()), table_(wait_) {}
  ~ScopedPollWait()
  {
    if (wait_) process_poll_close.send(wait_);
  }
  ScopedPollWait(const ScopedPollWait &) = delete;
  ScopedPollWait &operator=(const ScopedPollWait &) = delete;

  void watch(void *channel)
  {
    if (wait_) process_poll_watch.send(wait_, channel);
  }

  void set_deadline(unsigned long deadline)
  {
    if (wait_) process_poll_deadline.send(wait_, deadline);
  }

  void sleep(bool interruptible = true)
  {
    if (wait_) process_poll_sleep.send(wait_, interruptible);
  }

  bool failed() const { return !wait_ || process_poll_failed.send(wait_); }
  xv::sync::PollTable *table() { return wait_ ? &table_ : nullptr; }

private:
  xv::process::WaitHandle wait_;
  Table table_;
};
}
