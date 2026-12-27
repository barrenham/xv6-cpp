module;
#include "kernel/services/process/boundary/status.h"
#include "kernel/io/filesystem_types.h"
#include "kernel/io/address_space_handle.h"
#include "kernel/io/scheduler_task.h"
#include "kernel/routing/boundary/kernel_work.h"

module xv.process:manager;

import :task_tokens;
import :exec;
import xv.message_router;

namespace xv::process
{
class Process;
class PollWait;
struct Context;
struct TrapFrame;
}

namespace xv::process::internal
{
using ProcessInfo = xv::process_abi::ProcessInfo;
using ThreadInfo = xv::process_abi::ThreadInfo;

#define XV_PROCESS_ROUTE(name, signature) inline constinit xv::routes::Request<signature> name;
#include "kernel/services/process/modules/manager/internal/routes.inc"
#undef XV_PROCESS_ROUTE

int process_id(const Process &process);
Process &group_leader(Process &process);
bool threaded_group(const Process &process);
bool group_exit_requested(const Process &process);
bool exec_stopped(const Process &process);
void request_group_exit(Process &process, int status, int signal);

xv::memory::AddressSpace &address_space(const Process &process);
xv::memory::AddressSpace *user_address_space(const Process &process);
xv::process_abi::CredentialState credential_snapshot(const Process &process);
void inherit_credentials(Process &child, const Process &parent);
void apply_exec_credentials(Process &process, unsigned uid, unsigned gid, unsigned mode);
int set_credential_uid(Process &process, unsigned value, bool effective_only);
int set_credential_gid(Process &process, unsigned value, bool effective_only);
int set_credential_groups(Process &process, const unsigned *groups, unsigned count);
unsigned set_creation_mask(Process &process, unsigned mask);
xv::fs::ProcessFiles &file_context(Process &process);
xv::fs::File *pin_file(Process &process, int descriptor);
void clear_file_pins(Process &process);
void mark_filesystem_worker(Process &process);
bool filesystem_worker(const Process &process);

xv::scheduling::Task *scheduling_task(const Process &process);
unsigned long kernel_stack(const Process &process);
unsigned long trap_frame_address(const Process &process);
TrapFrame *registers(Process &process);
Context &switch_context(Process &process);
void begin_cpu_accounting(Process &process, unsigned long ticks);
void end_cpu_accounting(Process &process, unsigned long ticks);
bool create_process_image(Process &process, xv::memory::AddressSpace &image, bool describe);
void reset_exec_signals(Process &process);
void save_exec_snapshot(Process &process, ExecSnapshot &snapshot);

class SignalOperations
{
public:
  static bool is_killed(const Process &process);
  static void request_kill(Process &process);
  static int termination_status(const Process &process, int *signal);
  static bool stop_requested(const Process &process);
  static int action(Process &process, int signal, unsigned long address,
                    unsigned long old, unsigned long restorer);
  static int mask(Process &process, int how, unsigned long address, unsigned long old);
  static int pending(Process &process, unsigned long address);
  static int suspend(Process &process, unsigned long address);
  static bool enter_handler(Process &process);
  static unsigned long return_from_handler(Process &process);
  static void begin_system_call(Process &process);
  static long finish_system_call(Process &process, unsigned flags, unsigned long argument, long result);

private:
  struct SignalActionFlow;
  struct SignalMaskFlow;
  struct SignalSuspendFlow;
  struct EnterSignalFlow;
  struct ReturnSignalFlow;
};

void prepare_wait(void *channel, bool interruptible);
void sleep_current();
void wire_poll_routes();

inline constinit xv::routes::Request<void(void *)> wake_one;
inline constinit xv::routes::Request<PollWait()> create_poll_wait;
inline constinit xv::routes::Request<void(unsigned long)> expire_timers;
inline constinit xv::routes::Request<unsigned long()> next_timer;
}
