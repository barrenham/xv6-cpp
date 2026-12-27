module;
#include "kernel/io/ipc_types.h"
#include "kernel/routing/boundary/upper/kernel_work.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/services/process/boundary/status.h"
#include "kernel/core/support/types.h"
#include "kernel/core/arch/riscv/register_constants.h"

#include "kernel/services/network/boundary/abi/socket.h"
#include "kernel/services/process/boundary/signal.h"
module xv.fs;
import xv.memory_routes;
import xv.kernel_services;
import xv.routes;

import xv.print;
import xv.io;

import xv.runtime;
import :platform;
import xv.arch;

namespace xv::fs
{
void
start_file_cache_reclaimer() {
  xv::routes::process_create_kernel_task.send("file-reclaim", xv::routes::KernelWork::FileReclaim);
}
} // namespace xv::fs

namespace xv::fs::detail
{
bool
bind_transport(int socket, int memory, unsigned payload, File *&peer, File *&bulk) {
  auto *p = xv::routes::process_pin_current_file.send(socket);
  auto *b = xv::routes::process_pin_current_file.send(memory);
  if (!p || !b || p == b)
  {
    return false;
  }
  auto *channel = xv::routes::ipc_query_local_socket.send(files().object(p));
  auto *shared = xv::routes::ipc_query_shared_memory.send(files().object(b));
  if (!channel || xv::routes::ipc_local_type.send(*channel) != SOCK_SEQPACKET || !xv::routes::ipc_local_connected.send(*channel) ||
      !shared || !xv::routes::ipc_shared_writable.send(*shared) || xv::routes::ipc_shared_length.send(*shared) < payload)
  {
    return false;
  }
  peer = files().retain(p);
  bulk = files().retain(b);
  return true;
}

void
broken_pipe() {
  xv::routes::process_send_signal.send(xv::routes::process_task_id.send(), SIGPIPE);
}

void
cancel_transport(File *peer) {
  if (peer)
  {
    xv::routes::ipc_local_cancel.send(*xv::routes::ipc_query_local_socket.send(files().object(peer)));
  }
}

bool
exchange_transport(File *peer, void *request, void *response, unsigned bytes,
                   unsigned long deadline) {
  auto *channel = xv::routes::ipc_query_local_socket.send(files().object(peer));
  iovec out{request, bytes}, in{response, bytes};
  xv::ipc::Rights rights;
  unsigned flags = 0;
  if (xv::routes::ipc_local_send.send(*channel, &out, 1, false, MSG_NOSIGNAL | xv::ipc::KernelWait, rights,
                    deadline) != int(bytes))
  {
    return false;
  }
  int count =
      xv::routes::ipc_local_receive.send(*channel, &in, 1, false, xv::ipc::KernelWait, rights, flags, deadline);
  bool valid =
      count == int(bytes) && !rights.count && !(flags & (MSG_TRUNC | MSG_CTRUNC));
  xv::routes::ipc_release_rights.send(rights);
  return valid;
}

int
copy_transport(File *bulk, unsigned long address, unsigned bytes, bool user,
               bool writing, unsigned offset) {
  auto *shared = xv::routes::ipc_query_shared_memory.send(files().object(bulk));
  int count = xv::routes::ipc_shared_copy.send(*shared, offset, reinterpret_cast<void *>(address), bytes, user, writing);
  return count == int(bytes) ? count : -1;
}
unsigned long cache_ticks() { return xv::routes::timer_clock_ticks.send(); }
unsigned long monotonic_milliseconds() { return xv::routes::monotonic_milliseconds.send(); }
bool wait_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline)
{
  bool valid;
  {
    xv::routes::ScopedPollWait<> wait;
    wait.watch(channel);
    wait.set_deadline(deadline);
    valid = !wait.failed();
    lock.release();
    if (valid) wait.sleep(false);
  }
  lock.acquire();
  return valid;
}
bool cpu_record(unsigned index,CpuRecord &record)
{
  xv::arch::CpuHardware hardware;if(!xv::routes::hardware_cpu_info.send(index, hardware))return false;
  record={hardware.hart,hardware.isa,hardware.vendor,hardware.architecture,hardware.implementation};return true;
}
bool cpu_time(unsigned index,CpuTime &record)
{
  xv::stats::Cpu source;if(!xv::routes::process_cpu_statistics.send(index,source))return false;
  record={source.user,source.system,source.idle,source.interrupts};return true;
}
SystemCounts system_counts()
{auto source=xv::routes::process_system_statistics.send();return {source.switches,source.processes};}
unsigned long epoch_seconds(){return xv::routes::drivers_realtime_seconds.send();}
unsigned long boot_epoch_seconds(){return xv::routes::drivers_boot_time_seconds.send();}
const char *kernel_version()
{return "xv6-cpp version " XV_KERNEL_VERSION " (" XV_KERNEL_COMPILER ")\n";}
Identity identity(bool real)
{
  auto credentials = xv::routes::process_credentials_snapshot.send();
  Identity result;
  result.uid = real ? credentials.uid : credentials.effective_uid;
  result.gid = real ? credentials.gid : credentials.effective_gid;
  result.group_count = credentials.group_count;
  result.mask = credentials.mask;
  for (unsigned i = 0; i < result.group_count; ++i) result.groups[i] = credentials.groups[i];
  return result;
}
bool process_after(int after, ProcessRecord &result)
{
  xv::process_abi::ProcessInfo value;
  if (!xv::routes::process_snapshot_after.send(after, value)) return false;
  result.pid = value.pid; result.parent = value.parent;
  result.group = value.group; result.session = value.session;
  result.uid = value.uid; result.effective_uid = value.effective_uid;
  result.gid = value.gid; result.effective_gid = value.effective_gid;
  result.bytes = value.bytes; result.state = value.state;
  xv::runtime::move(result.name, value.name, sizeof(result.name));
  return true;
}
int current_pid() { return xv::routes::process_task_id.send(); }
int current_tid() { return xv::routes::process_task_thread_id.send(); }
bool process_exec_text(unsigned pid,bool environment,PageBuffer &buffer)
{return xv::routes::process_inspect_exec.send(int(pid),environment ? xv::process_abi::ExecField::Environment:xv::process_abi::ExecField::CommandLine, buffer, ~0U);}
int descriptor_snapshot(int pid, DescriptorRecord *records, unsigned capacity)
{
  FileInfo entries[DescriptorTable::Capacity]{};
  if (capacity < DescriptorTable::Capacity ||
      xv::routes::process_inspect_files.send(pid, entries, DescriptorTable::Capacity, ~0U) < 0) return -1;
  unsigned count = 0;
  for (unsigned i = 0; i < DescriptorTable::Capacity; ++i)
    if (entries[i].identity) records[count++] = {static_cast<int>(i), entries[i]};
  return count;
}
unsigned long uptime_ticks() { return xv::routes::timer_uptime.send(); }
void memory_info(unsigned long &total_kib, unsigned long &free_kib)
{
  xv::routes::memory_info.send(total_kib, free_kib);
}
void prepare_interruptible_sleep(void *channel)
{
  xv::routes::process_prepare_interruptible_sleep.send(channel);
}

void prepare_sleep(void *channel)
{
  xv::routes::process_prepare_sleep.send(channel);
}

void sleep()
{
  xv::routes::process_sleep.send();
}

void wakeup(void *channel)
{
  xv::routes::process_wakeup.send(channel);
}

bool killed()
{
  return xv::routes::process_task_is_killed.send();
}

Inode *current_directory()
{
  return retain_working_directory(xv::routes::process_file_context.send());
}

int copy_in(void *destination, bool user, unsigned long source, unsigned count)
{
  return xv::routes::process_copy_in.send(destination, user, source, count);
}

int copy_out(bool user, unsigned long destination, const void *source, unsigned count)
{
  return xv::routes::process_copy_out.send(user, destination, source, count);
}

void *allocate_page()
{
  return xv::routes::memory_allocate_page.send(0);
}

void synchronize_file_mappings()
{
  xv::routes::process_synchronize_file_mappings.send();
}

bool
mapping_fault_safe() {
  return xv::arch::intr_get() && can_reclaim_file_objects();
}

bool
filesystem_service_context() {
  return xv::routes::process_current_filesystem_worker.send();
}

void release_frame(void *page)
{
  xv::routes::memory_release_page.send(page);
}

void
retain_frame(void *page) {
  xv::routes::memory_retain_page.send(page);
}

void
revoke_frame(void *page) {
  xv::routes::memory_revoke_page.send(page);
}

unsigned
reclaim_inactive_mappings() {
  return xv::routes::process_reclaim_inactive_mappings.send();
}

unsigned long
free_physical_pages() {
  return xv::routes::memory_free_pages.send();
}

unsigned long
revoked_physical_pages() {
  return xv::routes::memory_revoked_pages.send();
}

void
reclaim_sleep(unsigned milliseconds) {
  xv::routes::ScopedPollWait<> wait;
  wait.set_deadline(monotonic_milliseconds() + milliseconds);
  wait.sleep(false);
}

void free_page(void *page)
{
  xv::routes::memory_free_page.send(page, 0);
}

void move(void *destination, const void *source, unsigned count)
{
  xv::runtime::move(destination, source, count);
}

void fill(void *destination, int value, unsigned count)
{
  xv::runtime::fill(destination, value, count);
}

int compare(const char *first, const char *second, unsigned count)
{
  return xv::runtime::compare_text(first, second, count);
}

void copy_fixed(char *destination, const char *source, unsigned count)
{
  xv::runtime::copy_fixed(destination, source, count);
}

void report(const char *message, int first, int second)
{
  xv::print::printk(message, first, second);
}

[[noreturn]] void fail(const char *message)
{
  xv::print::panic(message);
}
} // namespace xv::fs::detail

namespace xv::fs::detail
{
bool virtual_memory_context()
{
  auto *space = xv::routes::process_current_address_space_if_running.send();
  return space && xv::routes::vm_operation_held.send(*space);
}
}
