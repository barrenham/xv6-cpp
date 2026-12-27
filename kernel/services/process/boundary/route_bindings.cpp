module;
#include "kernel/routing/internal/member_receiver.h"
#include "kernel/services/process/boundary/status.h"

module xv.process;

import :api;
import :arch;
import :address_space;
import :manager;
import :exec;

import xv.kernel_services;
import xv.routes;
import xv.memory_routes;

namespace xv::process
{
void wire_service_routes()
{
  using namespace xv::routes;
  process_initialize.bind(initialize);
  process_create_initial.bind(create_initial_process);
  xv::routes::process_claim_terminal.bind(claim_terminal);
  xv::routes::process_copy_in.bind(copy_in);
  xv::routes::process_cpu_id.bind(cpu_id);
  xv::routes::process_cpu_statistics.bind(cpu_statistics);
  xv::routes::process_create_kernel_task.bind(create_kernel_task);
  xv::routes::process_create_session.bind(create_session);
  xv::routes::process_create_thread.bind(create_thread);
  xv::routes::process_current_address_space_if_running.bind(current_address_space_if_running);
  xv::routes::process_has_current_task.bind(has_current_task);
  xv::routes::process_running_thread_id.bind(running_thread_id);
  xv::routes::process_current_filesystem_worker.bind(current_filesystem_worker);
  xv::routes::process_current_kernel_stack.bind(current_kernel_stack);
  xv::routes::process_current_cpu_lock_depth.bind(current_cpu_lock_depth);
  xv::routes::process_current_cpu_identity.bind(current_cpu_identity);
  xv::routes::process_load_current_executable.bind(load_current_executable);
  xv::routes::process_current_address_space.bind(current_address_space);
  xv::routes::process_file_context.bind(file_context);
  xv::routes::process_pin_current_file.bind(pin_current_file);
  xv::routes::process_deliver_signals.bind(deliver_signals);
  xv::routes::process_detach_terminal.bind(detach_terminal);
  xv::routes::process_dump.bind(dump);
  xv::routes::process_enter_user_mappings.bind(enter_user_mappings);
  xv::routes::process_execute.bind(execute);
  xv::routes::process_exit_process.bind(exit_process);
  xv::routes::process_exit_thread.bind(exit_thread);
  xv::routes::process_fork_process.bind(fork_process);
  xv::routes::process_get_process_group.bind(get_process_group);
  xv::routes::process_get_session.bind(get_session);
  xv::routes::process_inspect_exec.bind(inspect_exec);
  xv::routes::process_inspect_files.bind(inspect_files);
  xv::routes::process_join_thread.bind(join_thread);
  xv::routes::process_kill.bind(kill);
  xv::routes::process_leave_user_mappings.bind(leave_user_mappings);
  xv::routes::process_may_read_terminal.bind(may_read_terminal);
  xv::routes::process_pin_controlling_terminal.bind(pin_controlling_terminal);
  xv::routes::process_post_terminal_interrupt.bind(post_terminal_interrupt);
  xv::routes::process_prepare_interruptible_sleep.bind(prepare_interruptible_sleep);
  xv::routes::process_prepare_sleep.bind(prepare_sleep);
  xv::routes::process_reclaim_inactive_mappings.bind(reclaim_inactive_mappings);
  xv::routes::process_send_signal.bind(send_signal);
  xv::routes::process_set_process_group.bind(set_process_group);
  xv::routes::process_set_signal_disposition.bind(set_signal_disposition);
  xv::routes::process_set_terminal_foreground.bind(set_terminal_foreground);
  xv::routes::process_signal_thread.bind(signal_thread);
  xv::routes::process_sleep.bind(sleep);
  xv::routes::process_snapshot_after.bind(snapshot_after);
  xv::routes::process_snapshot_thread_after.bind(snapshot_thread_after);
  xv::routes::process_synchronize_file_mappings.bind(synchronize_file_mappings);
  xv::routes::process_system_statistics.bind(system_statistics);
  xv::routes::process_terminal_foreground.bind(terminal_foreground);
  xv::routes::process_wait.bind(wait);
  xv::routes::process_wait_for_child.bind(wait_for_child);
  xv::routes::process_wait_for_generation.bind(wait_for_generation);
  xv::routes::process_wait_locked_until.bind(wait_locked_until);
  xv::routes::process_wait_word.bind(wait_word);
  xv::routes::process_wake_word.bind(wake_word);
  xv::routes::process_wakeup.bind(wakeup);
  xv::routes::process_wakeup_one.bind(wakeup_one);
  xv::routes::process_task_id.bind(xv::routes::member_receiver<&xv::process::Process::id, &xv::process::current>);
  xv::routes::process_task_is_killed.bind(xv::routes::member_receiver<&xv::process::Process::is_killed, &xv::process::current>);
  xv::routes::process_task_kernel_stack.bind(xv::routes::member_receiver<&xv::process::Process::kernel_stack, &xv::process::current>);
  xv::routes::process_task_mark_filesystem_worker.bind(xv::routes::member_receiver<&xv::process::Process::mark_filesystem_worker, &xv::process::current>);
  xv::routes::process_task_request_kill.bind(xv::routes::member_receiver<&xv::process::Process::request_kill, &xv::process::current>);
  xv::routes::process_task_signal_action.bind(xv::routes::member_receiver<&xv::process::Process::signal_action, &xv::process::current>);
  xv::routes::process_task_signal_mask.bind(xv::routes::member_receiver<&xv::process::Process::signal_mask, &xv::process::current>);
  xv::routes::process_task_signal_pending.bind(xv::routes::member_receiver<&xv::process::Process::signal_pending, &xv::process::current>);
  xv::routes::process_task_signal_return.bind(xv::routes::member_receiver<&xv::process::Process::signal_return, &xv::process::current>);
  xv::routes::process_task_signal_suspend.bind(xv::routes::member_receiver<&xv::process::Process::signal_suspend, &xv::process::current>);
  xv::routes::process_task_termination_status.bind(xv::routes::member_receiver<&xv::process::Process::termination_status, &xv::process::current>);
  xv::routes::process_task_thread_id.bind(xv::routes::member_receiver<&xv::process::Process::thread_id, &xv::process::current>);
  xv::routes::process_task_trap_frame_address.bind(xv::routes::member_receiver<&xv::process::Process::trap_frame_address, &xv::process::current>);
  xv::routes::process_credentials_snapshot.bind([] {
    auto *task = current();
    return task ? internal::credential_snapshot(*task) : xv::process_abi::CredentialState{};
  });
  xv::routes::process_credentials_set_uid.bind([](unsigned value, bool effective_only) {
    return internal::set_credential_uid(*current(), value, effective_only);
  });
  xv::routes::process_credentials_set_gid.bind([](unsigned value, bool effective_only) {
    return internal::set_credential_gid(*current(), value, effective_only);
  });
  xv::routes::process_credentials_set_mask.bind([](unsigned mask) { return internal::set_creation_mask(*current(), mask); });
  xv::routes::process_credentials_set_groups.bind([](const unsigned *groups, unsigned count) {
    return internal::set_credential_groups(*current(), groups, count);
  });
  xv::routes::process_task_pin_cpu.bind(xv::routes::member_receiver<&xv::process::Process::pin_cpu, &xv::process::current>);
  xv::routes::process_task_begin_system_call.bind(xv::routes::member_receiver<&xv::process::Process::begin_system_call, &xv::process::current>);
  xv::routes::process_task_finish_system_call.bind(xv::routes::member_receiver<&xv::process::Process::finish_system_call, &xv::process::current>);
  xv::routes::process_task_stop_requested.bind(xv::routes::member_receiver<&xv::process::Process::stop_requested, &xv::process::current>);
  xv::routes::process_task_debug_name.bind(xv::routes::member_receiver<&xv::process::Process::debug_name, &xv::process::current>);
  xv::routes::process_vm_synchronize.bind(xv::process::synchronize_address_space);
  xv::routes::process_vm_wake.bind(xv::process::wake_address_space);
  xv::routes::process_copy_out.bind(xv::process::copy_out);
  xv::routes::process_interrupted.bind([] {
    auto *task = xv::process::current();
    return task && task->is_killed();
  });
  xv::routes::timer_account.bind(xv::process::account_timer);
  xv::routes::process_timer.bind(xv::process::poll_timer_tick);
  xv::routes::process_signals.bind(xv::process::service_signal_notifications);
  xv::routes::external_irq_account.bind(xv::process::account_external_interrupt);
  xv::routes::next_process_deadline.bind(xv::process::next_timer_deadline);
  wire_execution_routes();
  wire_poll_routes();
}
}
