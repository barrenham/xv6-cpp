# Process service API

[简体中文](api.zh-CN.md)

## Service boundary

### `boundary/api.cppm`

<a id="process-initialize-21785abef"></a>
#### `xv::process::initialize`

[Source](../../../kernel/services/process/boundary/api.cppm#L12)

```doxygen
@fn void xv::process::initialize()
@brief Initialize the process registry, waits and groups, then bind internal requests. Called
once during boot.
```

<a id="process-create-initial-process-432cacb12"></a>
#### `xv::process::create_initial_process`

[Source](../../../kernel/services/process/boundary/api.cppm#L13)

```doxygen
@fn void xv::process::create_initial_process()
@brief Create and publish the initial user task. Boot must have initialized the process manager
and its route handlers.
```

<a id="process-fork-process-a3bd38bcb"></a>
#### `xv::process::fork_process`

[Source](../../../kernel/services/process/boundary/api.cppm#L14)

```doxygen
@fn int xv::process::fork_process()
@brief Clone the caller's address space, file context and process state. Returns the child's PID
to the parent or a negative value on failure. The child resumes with zero.
```

<a id="process-current-address-space-c75aae849"></a>
#### `xv::process::current_address_space`

[Source](../../../kernel/services/process/boundary/api.cppm#L15)

```doxygen
@fn AddressSpace &xv::process::current_address_space()
@brief Borrow the current task's address space. Requires a running task with a user address
space.
```

<a id="process-current-address-space-if-running-19150d79e"></a>
#### `xv::process::current_address_space_if_running`

[Source](../../../kernel/services/process/boundary/api.cppm#L16)

```doxygen
@fn AddressSpace *xv::process::current_address_space_if_running()
@brief Borrow the current task's user address space, or return nullptr on an idle hart or in a
kernel-only task.
```

<a id="process-has-current-task-27425abd3"></a>
#### `xv::process::has_current_task`

[Source](../../../kernel/services/process/boundary/api.cppm#L17)

```doxygen
@fn bool xv::process::has_current_task()
@brief Return whether the calling hart is executing a process or a kernel task.
```

<a id="process-running-thread-id-1939257b1"></a>
#### `xv::process::running_thread_id`

[Source](../../../kernel/services/process/boundary/api.cppm#L18)

```doxygen
@fn int xv::process::running_thread_id()
@brief Return the current task identifier, or zero on an idle hart. Kernel tasks use negative
identifiers.
```

<a id="process-current-filesystem-worker-1767151dd"></a>
#### `xv::process::current_filesystem_worker`

[Source](../../../kernel/services/process/boundary/api.cppm#L19)

```doxygen
@fn bool xv::process::current_filesystem_worker()
@brief Return whether the current task was marked as a filesystem worker. An idle hart returns
false.
```

<a id="process-current-kernel-stack-3205536bf"></a>
#### `xv::process::current_kernel_stack`

[Source](../../../kernel/services/process/boundary/api.cppm#L20)

```doxygen
@fn unsigned long xv::process::current_kernel_stack()
@brief Return the current task's kernel stack base, or zero on an idle hart.
```

<a id="process-current-cpu-lock-depth-260600125"></a>
#### `xv::process::current_cpu_lock_depth`

[Source](../../../kernel/services/process/boundary/api.cppm#L21)

```doxygen
@fn unsigned xv::process::current_cpu_lock_depth()
@brief Return the local interrupt-disable nesting depth tracked by the synchronization service.
```

<a id="process-current-cpu-identity-d129fc534"></a>
#### `xv::process::current_cpu_identity`

[Source](../../../kernel/services/process/boundary/api.cppm#L22)

```doxygen
@fn void *xv::process::current_cpu_identity()
@brief Return the synchronization service's opaque identity for the calling hart.
```

<a id="process-load-current-executable-38d5c2d54"></a>
#### `xv::process::load_current_executable`

[Source](../../../kernel/services/process/boundary/api.cppm#L23)

```doxygen
@fn int xv::process::load_current_executable(const void *, unsigned long, const char *, char *const *, char *const *)
@brief Replace the current image from a borrowed memory buffer. The path names the image for
diagnostics. Argument and environment vectors are null-terminated. Returns the new argument
count or a negative error.
```

<a id="process-file-context-f884f06c5"></a>
#### `xv::process::file_context`

[Source](../../../kernel/services/process/boundary/api.cppm#L25)

```doxygen
@fn xv::fs::ProcessFiles &xv::process::file_context()
@brief Borrow the filesystem context shared by the current thread group. Requires a running user
task.
```

<a id="process-pin-current-file-6549ffb3b"></a>
#### `xv::process::pin_current_file`

[Source](../../../kernel/services/process/boundary/api.cppm#L26)

```doxygen
@fn xv::fs::File *xv::process::pin_current_file(int descriptor)
@brief Borrow the open file behind a descriptor until syscall cleanup, or return nullptr. The
pin survives concurrent close or descriptor reuse.
```

<a id="process-create-thread-09e6fa270"></a>
#### `xv::process::create_thread`

[Source](../../../kernel/services/process/boundary/api.cppm#L27)

```doxygen
@fn long xv::process::create_thread(unsigned long entry, unsigned long argument, unsigned long stack, unsigned long tls)
@brief Start an execution context in the caller's thread group. Returns a positive TID or a
negative errno value.
@param entry User instruction address where the new thread starts.
@param argument Value passed in the first argument register.
@param stack User stack top. The address must be 16-byte aligned.
@param tls Initial value for the thread pointer register.
```

<a id="process-join-thread-173ca43ce"></a>
#### `xv::process::join_thread`

[Source](../../../kernel/services/process/boundary/api.cppm#L29)

```doxygen
@fn int xv::process::join_thread(int tid, unsigned long result)
@brief Join a sibling and optionally write its result to a caller user address. Returns zero or
a negative errno value. A failed copy leaves the target joinable.
```

<a id="process-signal-thread-92b9cee94"></a>
#### `xv::process::signal_thread`

[Source](../../../kernel/services/process/boundary/api.cppm#L30)

```doxygen
@fn int xv::process::signal_thread(int tid, int signal)
@brief Send a signal to the caller or another live thread in its group. Returns zero or a
negative errno value.
```

<a id="process-wait-word-737f77e01"></a>
#### `xv::process::wait_word`

[Source](../../../kernel/services/process/boundary/api.cppm#L31)

```doxygen
@fn int xv::process::wait_word(unsigned long address, unsigned expected, unsigned long deadline = 0)
@brief Wait in the caller's thread group while an aligned user word equals the expected value.
The deadline is absolute monotonic milliseconds, with zero meaning no timeout.
@retval -EAGAIN The user word changed before the wait was registered.
@retval -EFAULT The word could not be read.
@retval -EINTR The waiting thread was killed.
@retval -ETIMEDOUT The deadline elapsed before a matching wakeup.
@retval -ENOMEM Wait subscriptions could not be established.
@return Zero otherwise. The caller must recheck the user word.
```

<a id="process-wake-word-84b394d11"></a>
#### `xv::process::wake_word`

[Source](../../../kernel/services/process/boundary/api.cppm#L32)

```doxygen
@fn int xv::process::wake_word(unsigned long address, unsigned count)
@brief Wake up to the requested number of waiters on an aligned user word in the caller's thread
group. Returns the number woken or a negative errno value.
```

<a id="process-exit-thread-aa28774d6"></a>
#### `xv::process::exit_thread`

[Source](../../../kernel/services/process/boundary/api.cppm#L34)

```doxygen
@fn void xv::process::exit_thread(unsigned long result)
@brief Terminate the current thread with a join result. The last live thread completes process
exit.
```

<a id="process-exit-process-bcb758a76"></a>
#### `xv::process::exit_process`

[Source](../../../kernel/services/process/boundary/api.cppm#L35)

```doxygen
@fn void xv::process::exit_process(int status)
@brief Request thread-group exit with a plain status. This call never returns.
```

<a id="process-wait-da6e5275b"></a>
#### `xv::process::wait`

[Source](../../../kernel/services/process/boundary/api.cppm#L36)

```doxygen
@fn int xv::process::wait(unsigned long status_address)
@brief Reap a child and optionally write its plain exit status to a caller user address. Returns
the child PID or -1.
```

<a id="process-wait-for-child-4dc9c1471"></a>
#### `xv::process::wait_for_child`

[Source](../../../kernel/services/process/boundary/api.cppm#L37)

```doxygen
@fn int xv::process::wait_for_child(int pid, unsigned long status_address, int options)
@brief Wait for a selected child event and optionally write POSIX-style encoded status. Returns
the PID, zero for a nonblocking wait without an event, or -1.
@param pid Positive PID, -1 for any child, zero for the caller's group, or a negative group ID.
@param status_address Optional user address for the encoded status. Zero discards it.
@param options Bit mask of WNOHANG, WUNTRACED and WCONTINUED.
```

<a id="process-kill-27d312fa3"></a>
#### `xv::process::kill`

[Source](../../../kernel/services/process/boundary/api.cppm#L38)

```doxygen
@fn int xv::process::kill(int pid)
@brief Request termination of the identified user process using the legacy kill operation.
Returns zero on success or -1 if no target can be killed.
```

<a id="process-send-signal-598c33bcd"></a>
#### `xv::process::send_signal`

[Source](../../../kernel/services/process/boundary/api.cppm#L39)

```doxygen
@fn int xv::process::send_signal(int target, int signal)
@brief Send a standard signal to the selected process or group. Signal zero checks existence and
permission without delivering a signal.
@param target Positive PID, zero for the caller's group, or a group ID encoded as a value below
-1.
@param signal A supported signal number or zero.
```

<a id="process-deliver-signals-0c1583f18"></a>
#### `xv::process::deliver_signals`

[Source](../../../kernel/services/process/boundary/api.cppm#L40)

```doxygen
@fn void xv::process::deliver_signals()
@brief Process pending stop, continue, termination and handler delivery for the current task
before it returns to user mode.
```

<a id="process-set-signal-disposition-d4e16694f"></a>
#### `xv::process::set_signal_disposition`

[Source](../../../kernel/services/process/boundary/api.cppm#L41)

```doxygen
@fn int xv::process::set_signal_disposition(int signal, int action)
@brief Set the legacy default or ignore action on the current process. Returns the previous
disposition or -1.
```

<a id="process-post-terminal-interrupt-ca0e41eb8"></a>
#### `xv::process::post_terminal_interrupt`

[Source](../../../kernel/services/process/boundary/api.cppm#L42)

```doxygen
@fn void xv::process::post_terminal_interrupt(void *terminal, int signal)
@brief Post a signal to the terminal's foreground group for deferred delivery processing.
```

<a id="process-service-signal-notifications-ec55475b3"></a>
#### `xv::process::service_signal_notifications`

[Source](../../../kernel/services/process/boundary/api.cppm#L43)

```doxygen
@fn void xv::process::service_signal_notifications()
@brief Drain deferred signal and child notifications at a point where the process locks can be
taken.
```

<a id="process-pin-controlling-terminal-aaf675d0d"></a>
#### `xv::process::pin_controlling_terminal`

[Source](../../../kernel/services/process/boundary/api.cppm#L44)

```doxygen
@fn void *xv::process::pin_controlling_terminal()
@brief Acquire a lifetime pin on the caller's controlling terminal. Returns nullptr without a
terminal or when it cannot be pinned. Release a successful pin through the device service.
```

<a id="process-claim-terminal-863047b30"></a>
#### `xv::process::claim_terminal`

[Source](../../../kernel/services/process/boundary/api.cppm#L45)

```doxygen
@fn int xv::process::claim_terminal(void *terminal)
@brief Assign a terminal to the calling session if permitted. Returns zero on success or a
negative error.
```

<a id="process-detach-terminal-21105d05c"></a>
#### `xv::process::detach_terminal`

[Source](../../../kernel/services/process/boundary/api.cppm#L46)

```doxygen
@fn void xv::process::detach_terminal(void *terminal)
@brief Drop session associations for the supplied terminal identity.
```

<a id="process-terminal-foreground-8cb74b1db"></a>
#### `xv::process::terminal_foreground`

[Source](../../../kernel/services/process/boundary/api.cppm#L47)

```doxygen
@fn int xv::process::terminal_foreground(void *terminal)
@brief Return the foreground process group for the caller's controlling terminal, or a negative
error.
```

<a id="process-set-terminal-foreground-cdef4ddee"></a>
#### `xv::process::set_terminal_foreground`

[Source](../../../kernel/services/process/boundary/api.cppm#L48)

```doxygen
@fn int xv::process::set_terminal_foreground(void *terminal, int group)
@brief Assign a process group in the caller's session to the controlling terminal. Returns zero
or a negative error.
```

<a id="process-may-read-terminal-8ab9bbb7d"></a>
#### `xv::process::may_read_terminal`

[Source](../../../kernel/services/process/boundary/api.cppm#L49)

```doxygen
@fn bool xv::process::may_read_terminal(void *terminal)
@brief Check whether the calling task can read the supplied terminal under the job-control
rules.
```

<a id="process-get-process-group-e235a26be"></a>
#### `xv::process::get_process_group`

[Source](../../../kernel/services/process/boundary/api.cppm#L50)

```doxygen
@fn int xv::process::get_process_group()
@brief Return the process group of the current process.
```

<a id="process-set-process-group-d386ec86c"></a>
#### `xv::process::set_process_group`

[Source](../../../kernel/services/process/boundary/api.cppm#L51)

```doxygen
@fn int xv::process::set_process_group(int pid, int group)
@brief Move the selected process into a process group subject to session and parent rules. Zero
PID selects self and zero group selects the target PID.
```

<a id="process-get-session-0af9387a2"></a>
#### `xv::process::get_session`

[Source](../../../kernel/services/process/boundary/api.cppm#L52)

```doxygen
@fn int xv::process::get_session(int pid)
@brief Return the session identifier for the selected process. Zero PID selects self.
```

<a id="process-create-session-11d26efee"></a>
#### `xv::process::create_session`

[Source](../../../kernel/services/process/boundary/api.cppm#L53)

```doxygen
@fn int xv::process::create_session()
@brief Make the caller a session and process-group leader. Returns the session identifier or -1.
```

<a id="process-reclaim-inactive-mappings-8c04edfca"></a>
#### `xv::process::reclaim_inactive_mappings`

[Source](../../../kernel/services/process/boundary/api.cppm#L54)

```doxygen
@fn unsigned xv::process::reclaim_inactive_mappings()
@brief Ask memory to reclaim inactive mappings from registered process address spaces. Returns
the accumulated number of pages reclaimed.
```

<a id="process-prepare-sleep-00116841e"></a>
#### `xv::process::prepare_sleep`

[Source](../../../kernel/services/process/boundary/api.cppm#L55)

```doxygen
@fn void xv::process::prepare_sleep(void *channel)
@brief Register the current task on a channel while the caller still holds the condition lock.
Release that lock before calling sleep().
```

<a id="process-prepare-interruptible-sleep-38d8e3976"></a>
#### `xv::process::prepare_interruptible_sleep`

[Source](../../../kernel/services/process/boundary/api.cppm#L56)

```doxygen
@fn void xv::process::prepare_interruptible_sleep(void *channel)
@brief Register an interruptible wait under the caller's condition lock. Release the lock before
calling sleep().
```

<a id="process-sleep-705362d5e"></a>
#### `xv::process::sleep`

[Source](../../../kernel/services/process/boundary/api.cppm#L57)

```doxygen
@fn void xv::process::sleep()
@brief Commit the prepared wait if it is still pending. A wakeup between prepare and sleep
cancels it.
```

<a id="process-wakeup-2a15c8d5a"></a>
#### `xv::process::wakeup`

[Source](../../../kernel/services/process/boundary/api.cppm#L58)

```doxygen
@fn void xv::process::wakeup(void *channel)
@brief Wake tasks waiting on the channel and notify its polling subscriptions.
```

<a id="process-wakeup-one-2eb706af6"></a>
#### `xv::process::wakeup_one`

[Source](../../../kernel/services/process/boundary/api.cppm#L59)

```doxygen
@fn void xv::process::wakeup_one(void *channel)
@brief Wake at most one sleeping task on the channel and notify its polling subscriptions.
```

<a id="process-make-poll-wait-3cf3acff6"></a>
#### `xv::process::make_poll_wait`

[Source](../../../kernel/services/process/boundary/api.cppm#L60)

```doxygen
@fn PollWait xv::process::make_poll_wait()
@brief Create a scoped wait for the current task. Scope exit removes its channel subscriptions
and deadline.
```

<a id="process-wire-poll-routes-0d2110aa0"></a>
#### `xv::process::wire_poll_routes`

[Source](../../../kernel/services/process/boundary/api.cppm#L61)

```doxygen
@fn void xv::process::wire_poll_routes()
@brief Bind the system routes for opening, using and closing poll wait handles. Called once by
service wiring.
```

<a id="process-wait-locked-until-e6f3be585"></a>
#### `xv::process::wait_locked_until`

[Source](../../../kernel/services/process/boundary/api.cppm#L62)

```doxygen
@fn void xv::process::wait_locked_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline)
@brief Watch a channel before releasing the caller's held lock. Return with that lock reacquired
after wakeup, interruption or the absolute monotonic millisecond deadline. Recheck the condition
on return.
```

<a id="process-wait-for-generation-be6ddc3dc"></a>
#### `xv::process::wait_for_generation`

[Source](../../../kernel/services/process/boundary/api.cppm#L63)

```doxygen
@fn void xv::process::wait_for_generation(unsigned long &generation, unsigned long observed, unsigned long deadline)
@brief Subscribe to generation changes before comparing with the observed value. Use an absolute
monotonic millisecond deadline or ~0UL for no deadline. Recheck the generation on return.
```

<a id="process-poll-timer-tick-a23f4752c"></a>
#### `xv::process::poll_timer_tick`

[Source](../../../kernel/services/process/boundary/api.cppm#L64)

```doxygen
@fn void xv::process::poll_timer_tick(unsigned long milliseconds)
@brief Notify poll waiters whose absolute millisecond deadlines have expired.
```

<a id="process-next-timer-deadline-04ead5ec0"></a>
#### `xv::process::next_timer_deadline`

[Source](../../../kernel/services/process/boundary/api.cppm#L65)

```doxygen
@fn unsigned long xv::process::next_timer_deadline()
@brief Return the earliest poll deadline in monotonic milliseconds, or ~0UL when none is armed.
```

<a id="process-create-kernel-task-e845f1a28"></a>
#### `xv::process::create_kernel_task`

[Source](../../../kernel/services/process/boundary/api.cppm#L67)

```doxygen
@fn void xv::process::create_kernel_task(const char *name, xv::routes::KernelWork work)
@brief Publish a permanent boot-time kernel task. It uses a kernel stack and never enters user
mode or accepts user signals.
```

<a id="process-dump-578e9bec9"></a>
#### `xv::process::dump`

[Source](../../../kernel/services/process/boundary/api.cppm#L68)

```doxygen
@fn void xv::process::dump()
@brief Print diagnostic information about registered process descriptors.
```

<a id="process-snapshot-after-f3a2d3161"></a>
#### `xv::process::snapshot_after`

[Source](../../../kernel/services/process/boundary/api.cppm#L69)

```doxygen
@fn bool xv::process::snapshot_after(int after, ProcessInfo &result)
@brief Copy the next process snapshot with PID greater than the cursor. Returns false at the end
of the scan.
```

<a id="process-snapshot-thread-after-85cb064ec"></a>
#### `xv::process::snapshot_thread_after`

[Source](../../../kernel/services/process/boundary/api.cppm#L70)

```doxygen
@fn bool xv::process::snapshot_thread_after(int after, int pid, ThreadInfo &result)
@brief Copy the next thread snapshot after the TID cursor, filtered by PID when nonzero. Returns
false at the end of the scan.
```

<a id="process-inspect-files-8d1f5ee7d"></a>
#### `xv::process::inspect_files`

[Source](../../../kernel/services/process/boundary/api.cppm#L71)

```doxygen
@fn int xv::process::inspect_files(int pid, xv::fs::DescriptorVisitor visitor, void *output, unsigned inspector = ~0U)
@brief Visit open-file summaries for the target PID, subject to inspector permissions. A null visitor counts entries.
@pre The visitor runs with the descriptor table locked and must not sleep or allocate.
@return The number of descriptors visited or a negative error.
@param inspector Effective UID to check. Only root can supply an explicit UID. ~0U uses the
current effective UID.
```

<a id="process-inspect-exec-5ea3b3f3d"></a>
#### `xv::process::inspect_exec`

[Source](../../../kernel/services/process/boundary/api.cppm#L72)

```doxygen
@fn bool xv::process::inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector = ~0U)
@brief Copy a selected executable snapshot field for the target PID, subject to inspector
permissions. Returns whether the snapshot was copied.
@param inspector Effective UID to check. Only root can supply an explicit UID. ~0U uses the
current effective UID.
```

<a id="process-copy-in-60ed3dedb"></a>
#### `xv::process::copy_in`

[Source](../../../kernel/services/process/boundary/api.cppm#L73)

```doxygen
@fn int xv::process::copy_in(void *destination, bool user, unsigned long source, unsigned long count)
@brief Copy count bytes into a kernel buffer from a user address in the current task or a kernel
address. Returns zero on success or a negative error.
```

<a id="process-copy-out-d69ac1cbd"></a>
#### `xv::process::copy_out`

[Source](../../../kernel/services/process/boundary/api.cppm#L74)

```doxygen
@fn int xv::process::copy_out(bool user, unsigned long destination, const void *source, unsigned long count)
@brief Copy count bytes from a kernel buffer to a user address in the current task or a kernel
address. Returns zero on success or a negative error.
```

### `boundary/execution.h`

<a id="process-systemcallarguments-559977695"></a>
#### `SystemCallArguments`

[Source](../../../kernel/services/process/boundary/execution.h#L5)

```doxygen
@brief User syscall register snapshot passed through the trap and syscall routes.
```

<a id="process-number-da808788b"></a>
#### `number`

[Source](../../../kernel/services/process/boundary/execution.h#L7)

```doxygen
@brief System call number read from the user register convention.
```

<a id="process-values-f02f2f400"></a>
#### `values`

[Source](../../../kernel/services/process/boundary/execution.h#L8)

```doxygen
@brief Six positional user argument values in register order.
```

<a id="process-userreturncontext-8e915212c"></a>
#### `UserReturnContext`

[Source](../../../kernel/services/process/boundary/execution.h#L11)

```doxygen
@brief Kernel-side return metadata used to prepare the trap frame before entering userspace.
```

<a id="process-kernel-page-table-15733164e"></a>
#### `kernel_page_table`

[Source](../../../kernel/services/process/boundary/execution.h#L13)

```doxygen
@brief Kernel page-table control value restored by the next user-origin trap.
```

<a id="process-kernel-stack-top-4cafce62c"></a>
#### `kernel_stack_top`

[Source](../../../kernel/services/process/boundary/execution.h#L14)

```doxygen
@brief Top of the task kernel stack for trap entry.
```

<a id="process-trap-entry-b3d0c03bc"></a>
#### `trap_entry`

[Source](../../../kernel/services/process/boundary/execution.h#L15)

```doxygen
@brief Kernel instruction address entered after the trampoline saves user state.
```

<a id="process-hart-b0d1f3bec"></a>
#### `hart`

[Source](../../../kernel/services/process/boundary/execution.h#L16)

```doxygen
@brief Hart index saved for the next user-origin trap.
```

### `boundary/poll_entry.cppm`

<a id="process-pollentry-8d3c19596"></a>
#### `PollEntry`

[Source](../../../kernel/services/process/boundary/poll_entry.cppm#L5)

```doxygen
@brief Intrusive subscription linking one PollWait owner to one opaque channel. WaitChannels
protects links while subscribed.
```

### `boundary/poll_wait.cppm`

<a id="process-pollwait-c07098bb2"></a>
#### `PollWait`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L12)

```doxygen
@brief Scoped multi-channel wait for one execution context.
@details Register channels before testing conditions so early notifications are retained. Only
the associated execution context drives the public methods. Destruction removes subscriptions
and cancels the deadline.
```

<a id="process-inlinesubscriptions-abfd765ca"></a>
#### `InlineSubscriptions`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L16)

```doxygen
@brief Number of channel registrations stored inline before extra pages are required.
```

<a id="process-pollwait-e68a14b7e"></a>
#### `xv::process::PollWait::PollWait`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L18)

```doxygen
@fn constexpr xv::process::PollWait::PollWait(Process &process, WaitChannels &channels)
@brief Create an inactive wait tied to a live descriptor and channel registry.
```

<a id="process-pollwait-0c028f77a"></a>
#### `xv::process::PollWait::~PollWait`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L23)

```doxygen
@fn xv::process::PollWait::~PollWait()
@brief Remove the deadline and every subscription and release any backing pages.
```

<a id="process-reservedwaits-32d3ca52f"></a>
#### `ReservedWaits`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L26)

```doxygen
@brief Reserved, allocation-free poll-handle slots in each descriptor.
```

<a id="process-open-4ac7b3378"></a>
#### `xv::process::PollWait::open`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L27)

```doxygen
@fn static PollWait *xv::process::PollWait::open(Process &process, WaitChannels &channels)
@brief Open a wait owned by the supplied execution context. Uses reserved storage when
available and returns nullptr if it cannot allocate another wait.
```

<a id="process-close-1d0351385"></a>
#### `xv::process::PollWait::close`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L28)

```doxygen
@fn static void xv::process::PollWait::close(PollWait &wait)
@brief Close a wait obtained through open(). The reference and any routed handle become
invalid.
```

<a id="process-watch-37244e124"></a>
#### `xv::process::PollWait::watch`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L29)

```doxygen
@fn void xv::process::PollWait::watch(void *channel)
@brief Subscribe to a channel under the associated registry. Check failed() before relying on
registration.
```

<a id="process-set-deadline-989625175"></a>
#### `xv::process::PollWait::set_deadline`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L30)

```doxygen
@fn void xv::process::PollWait::set_deadline(unsigned long milliseconds)
@brief Arm or replace the deadline using an absolute monotonic millisecond value.
```

<a id="process-cancel-deadline-9002ff18c"></a>
#### `xv::process::PollWait::cancel_deadline`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L31)

```doxygen
@fn void xv::process::PollWait::cancel_deadline()
@brief Remove any armed deadline without removing channel subscriptions.
```

<a id="process-sleep-b81152b82"></a>
#### `xv::process::PollWait::sleep`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L32)

```doxygen
@fn void xv::process::PollWait::sleep(bool interruptible = true)
@brief Sleep until notified or until the wait cannot block. With interruptible set, pending
signals can also end the wait. Recheck the caller condition on return.
```

<a id="process-failed-9102ad5cb"></a>
#### `xv::process::PollWait::failed`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L34)

```doxygen
@fn bool xv::process::PollWait::failed() const
@brief Return whether a registration failed for lack of resources.
```

<a id="process-triggered-c3cce8f67"></a>
#### `xv::process::PollWait::triggered`

[Source](../../../kernel/services/process/boundary/poll_wait.cppm#L39)

```doxygen
@fn bool xv::process::PollWait::triggered() const
@brief Return whether the registry has recorded a notification for this wait.
```

### `boundary/process.cppm`

<a id="process-wire-service-routes-fa96e9208"></a>
#### `xv::process::wire_service_routes`

[Source](../../../kernel/services/process/boundary/process.cppm#L5)

```doxygen
@fn void xv::process::wire_service_routes()
@brief Bind the kernel routes implemented by the process service.
@pre Call once during kernel service assembly, before the first process request.
@details Registers process, execution and polling handlers for other kernel services.
```

### `boundary/route_contracts.inc`

<a id="process-process-claim-terminal-a55d5e28c"></a>
#### `xv::routes::process_claim_terminal`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L1)

```doxygen
@var xv::routes::process_claim_terminal
@brief Assign a terminal to the calling session if permitted. Returns zero on success or a
negative error.
```

<a id="process-process-copy-in-4fc4a3feb"></a>
#### `xv::routes::process_copy_in`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L2)

```doxygen
@var xv::routes::process_copy_in
@brief Copy count bytes into a kernel buffer from a user address in the current task or a kernel
address. Returns zero on success or a negative error.
```

<a id="process-process-cpu-id-625bdbc5d"></a>
#### `xv::routes::process_cpu_id`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L3)

```doxygen
@var xv::routes::process_cpu_id
@brief Return the current hart index. Read it with interrupts disabled when the result must stay
local to the hart.
```

<a id="process-process-cpu-statistics-824e6eb21"></a>
#### `xv::routes::process_cpu_statistics`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L4)

```doxygen
@var xv::routes::process_cpu_statistics
@brief Copy the requested hart's accounting counters into a kernel output reference. Returns
false for an invalid hart index.
```

<a id="process-process-create-kernel-task-df60c5e5b"></a>
#### `xv::routes::process_create_kernel_task`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L5)

```doxygen
@var xv::routes::process_create_kernel_task
@brief Publish a permanent boot-time kernel task. It uses a kernel stack and never enters user
mode or accepts user signals.
```

<a id="process-process-create-session-96df1f64f"></a>
#### `xv::routes::process_create_session`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L6)

```doxygen
@var xv::routes::process_create_session
@brief Make the caller a session and process-group leader. Returns the session identifier or -1.
```

<a id="process-process-create-thread-c72e1a94d"></a>
#### `xv::routes::process_create_thread`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L7)

```doxygen
@var xv::routes::process_create_thread
@brief Start an execution context in the caller's thread group. Returns a positive TID or a
negative errno value.
```

<a id="process-process-current-address-space-if-running-f8cc21a6b"></a>
#### `xv::routes::process_current_address_space_if_running`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L8)

```doxygen
@var xv::routes::process_current_address_space_if_running
@brief Borrow the current task's user address space, or return nullptr on an idle hart or in a
kernel-only task.
```

<a id="process-process-has-current-task-6b24b8d74"></a>
#### `xv::routes::process_has_current_task`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L9)

```doxygen
@var xv::routes::process_has_current_task
@brief Return whether the calling hart is executing a process or a kernel task.
```

<a id="process-process-running-thread-id-8e7c733d8"></a>
#### `xv::routes::process_running_thread_id`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L10)

```doxygen
@var xv::routes::process_running_thread_id
@brief Return the current task identifier, or zero on an idle hart. Kernel tasks use negative
identifiers.
```

<a id="process-process-current-filesystem-worker-5b6ff8342"></a>
#### `xv::routes::process_current_filesystem_worker`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L11)

```doxygen
@var xv::routes::process_current_filesystem_worker
@brief Return whether the current task was marked as a filesystem worker. An idle hart returns
false.
```

<a id="process-process-current-kernel-stack-58d9390e2"></a>
#### `xv::routes::process_current_kernel_stack`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L12)

```doxygen
@var xv::routes::process_current_kernel_stack
@brief Return the current task's kernel stack base, or zero on an idle hart.
```

<a id="process-process-current-cpu-lock-depth-29a6ca3ca"></a>
#### `xv::routes::process_current_cpu_lock_depth`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L13)

```doxygen
@var xv::routes::process_current_cpu_lock_depth
@brief Return the local interrupt-disable nesting depth tracked by the synchronization service.
```

<a id="process-process-current-cpu-identity-a1cef739d"></a>
#### `xv::routes::process_current_cpu_identity`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L14)

```doxygen
@var xv::routes::process_current_cpu_identity
@brief Return the synchronization service's opaque identity for the calling hart.
```

<a id="process-process-load-current-executable-ab4ced78c"></a>
#### `xv::routes::process_load_current_executable`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L15)

```doxygen
@var xv::routes::process_load_current_executable
@brief Replace the current image from a borrowed memory buffer. The path names the image for
diagnostics. Argument and environment vectors are null-terminated. Returns the new argument
count or a negative error.
```

<a id="process-process-current-address-space-16d62c3f6"></a>
#### `xv::routes::process_current_address_space`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L16)

```doxygen
@var xv::routes::process_current_address_space
@brief Borrow the current task's address space. Requires a running task with a user address
space.
```

<a id="process-process-file-context-99801e648"></a>
#### `xv::routes::process_file_context`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L17)

```doxygen
@var xv::routes::process_file_context
@brief Borrow the filesystem context shared by the current thread group. Requires a running user
task.
```

<a id="process-process-pin-current-file-76e7f9ccd"></a>
#### `xv::routes::process_pin_current_file`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L18)

```doxygen
@var xv::routes::process_pin_current_file
@brief Borrow the open file behind a descriptor until syscall cleanup, or return nullptr. The
pin survives concurrent close or descriptor reuse.
```

<a id="process-process-deliver-signals-c2b921d13"></a>
#### `xv::routes::process_deliver_signals`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L19)

```doxygen
@var xv::routes::process_deliver_signals
@brief Process pending stop, continue, termination and handler delivery for the current task
before it returns to user mode.
```

<a id="process-process-detach-terminal-cb9491750"></a>
#### `xv::routes::process_detach_terminal`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L20)

```doxygen
@var xv::routes::process_detach_terminal
@brief Drop session associations for the supplied terminal identity.
```

<a id="process-process-dump-e1042a6a1"></a>
#### `xv::routes::process_dump`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L21)

```doxygen
@var xv::routes::process_dump
@brief Print diagnostic information about registered process descriptors.
```

<a id="process-process-enter-user-mappings-671ce2137"></a>
#### `xv::routes::process_enter_user_mappings`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L22)

```doxygen
@var xv::routes::process_enter_user_mappings
@brief Publish the local user translation epoch before returning through the trampoline.
```

<a id="process-process-execute-779a25bd8"></a>
#### `xv::routes::process_execute`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L23)

```doxygen
@var xv::routes::process_execute
@brief Load a filesystem executable into the current task using kernel-owned path, argument and
environment buffers.
```

<a id="process-process-exit-process-8c0503db8"></a>
#### `xv::routes::process_exit_process`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L24)

```doxygen
@var xv::routes::process_exit_process
@brief Request thread-group exit with a plain status. This call never returns.
```

<a id="process-process-exit-thread-addef658d"></a>
#### `xv::routes::process_exit_thread`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L25)

```doxygen
@var xv::routes::process_exit_thread
@brief Terminate the current thread with a join result. The last live thread completes process
exit.
```

<a id="process-process-fork-process-96d98cd4d"></a>
#### `xv::routes::process_fork_process`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L26)

```doxygen
@var xv::routes::process_fork_process
@brief Clone the caller's address space, file context and process state. Returns the child's PID
to the parent or a negative value on failure. The child resumes with zero.
```

<a id="process-process-get-process-group-68909402c"></a>
#### `xv::routes::process_get_process_group`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L27)

```doxygen
@var xv::routes::process_get_process_group
@brief Return the process group of the current process.
```

<a id="process-process-get-session-56c010f12"></a>
#### `xv::routes::process_get_session`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L28)

```doxygen
@var xv::routes::process_get_session
@brief Return the session identifier for the selected process. Zero PID selects self.
```

<a id="process-process-inspect-exec-28ae5024c"></a>
#### `xv::routes::process_inspect_exec`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L29)

```doxygen
@var xv::routes::process_inspect_exec
@brief Copy a selected executable snapshot field for the target PID, subject to inspector
permissions. Returns whether the snapshot was copied.
```

<a id="process-process-inspect-files-177fb64ef"></a>
#### `xv::routes::process_inspect_files`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L30)

```doxygen
@var xv::routes::process_inspect_files
@brief Visit open-file summaries for the target PID, subject to inspector permissions.
Returns the descriptor count or a negative error. A null visitor only counts entries.
```

<a id="process-process-join-thread-f13bff275"></a>
#### `xv::routes::process_join_thread`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L31)

```doxygen
@var xv::routes::process_join_thread
@brief Join a sibling and optionally write its result to a caller user address. Returns zero or
a negative errno value. A failed copy leaves the target joinable.
```

<a id="process-process-kill-eacbb1147"></a>
#### `xv::routes::process_kill`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L32)

```doxygen
@var xv::routes::process_kill
@brief Request termination of the identified user process using the legacy kill operation.
Returns zero on success or -1 if no target can be killed.
```

<a id="process-process-leave-user-mappings-d421f93df"></a>
#### `xv::routes::process_leave_user_mappings`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L33)

```doxygen
@var xv::routes::process_leave_user_mappings
@brief Leave the local user translation epoch on entry from user mode.
```

<a id="process-process-may-read-terminal-b02ea6e12"></a>
#### `xv::routes::process_may_read_terminal`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L34)

```doxygen
@var xv::routes::process_may_read_terminal
@brief Check whether the calling task can read the supplied terminal under the job-control
rules.
```

<a id="process-process-pin-controlling-terminal-e38423f2e"></a>
#### `xv::routes::process_pin_controlling_terminal`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L35)

```doxygen
@var xv::routes::process_pin_controlling_terminal
@brief Acquire a lifetime pin on the caller's controlling terminal. Returns nullptr without a
terminal or when it cannot be pinned. Release a successful pin through the device service.
```

<a id="process-process-post-terminal-interrupt-df79be2ad"></a>
#### `xv::routes::process_post_terminal_interrupt`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L36)

```doxygen
@var xv::routes::process_post_terminal_interrupt
@brief Post a signal to the terminal's foreground group for deferred delivery processing.
```

<a id="process-process-prepare-interruptible-sleep-0e4237ffc"></a>
#### `xv::routes::process_prepare_interruptible_sleep`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L37)

```doxygen
@var xv::routes::process_prepare_interruptible_sleep
@brief Register an interruptible wait under the caller's condition lock. Release the lock before
calling sleep().
```

<a id="process-process-prepare-sleep-f78cdd6f2"></a>
#### `xv::routes::process_prepare_sleep`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L38)

```doxygen
@var xv::routes::process_prepare_sleep
@brief Register the current task on a channel while the caller still holds the condition lock.
Release that lock before calling sleep().
```

<a id="process-process-reclaim-inactive-mappings-93a9b2844"></a>
#### `xv::routes::process_reclaim_inactive_mappings`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L39)

```doxygen
@var xv::routes::process_reclaim_inactive_mappings
@brief Ask memory to reclaim inactive mappings from registered process address spaces. Returns
the accumulated number of pages reclaimed.
```

<a id="process-process-send-signal-f1a50ab43"></a>
#### `xv::routes::process_send_signal`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L40)

```doxygen
@var xv::routes::process_send_signal
@brief Send a standard signal to the selected process or group. Signal zero checks existence and
permission without delivering a signal.
```

<a id="process-process-set-process-group-2150c8ba4"></a>
#### `xv::routes::process_set_process_group`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L41)

```doxygen
@var xv::routes::process_set_process_group
@brief Move the selected process into a process group subject to session and parent rules. Zero
PID selects self and zero group selects the target PID.
```

<a id="process-process-set-signal-disposition-8186545ff"></a>
#### `xv::routes::process_set_signal_disposition`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L42)

```doxygen
@var xv::routes::process_set_signal_disposition
@brief Set the legacy default or ignore action on the current process. Returns the previous
disposition or -1.
```

<a id="process-process-set-terminal-foreground-abffa1e48"></a>
#### `xv::routes::process_set_terminal_foreground`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L43)

```doxygen
@var xv::routes::process_set_terminal_foreground
@brief Assign a process group in the caller's session to the controlling terminal. Returns zero
or a negative error.
```

<a id="process-process-signal-thread-b7f0e164b"></a>
#### `xv::routes::process_signal_thread`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L44)

```doxygen
@var xv::routes::process_signal_thread
@brief Send a signal to the caller or another live thread in its group. Returns zero or a
negative errno value.
```

<a id="process-process-sleep-586a07a36"></a>
#### `xv::routes::process_sleep`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L45)

```doxygen
@var xv::routes::process_sleep
@brief Commit the prepared wait if it is still pending. A wakeup between prepare and sleep
cancels it.
```

<a id="process-process-snapshot-after-f8139171b"></a>
#### `xv::routes::process_snapshot_after`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L46)

```doxygen
@var xv::routes::process_snapshot_after
@brief Copy the next process snapshot with PID greater than the cursor. Returns false at the end
of the scan.
```

<a id="process-process-snapshot-thread-after-3d3982fbf"></a>
#### `xv::routes::process_snapshot_thread_after`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L47)

```doxygen
@var xv::routes::process_snapshot_thread_after
@brief Copy the next thread snapshot after the TID cursor, filtered by PID when requested.
Returns false at the end of the scan.
```

<a id="process-process-synchronize-file-mappings-3f82a30f8"></a>
#### `xv::routes::process_synchronize_file_mappings`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L48)

```doxygen
@var xv::routes::process_synchronize_file_mappings
@brief Wait for harts still using a superseded translation epoch after a file mapping change.
```

<a id="process-process-system-statistics-fefcd737b"></a>
#### `xv::routes::process_system_statistics`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L49)

```doxygen
@var xv::routes::process_system_statistics
@brief Snapshot the system-wide dispatch and process creation counters.
```

<a id="process-process-terminal-foreground-bbca100bd"></a>
#### `xv::routes::process_terminal_foreground`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L50)

```doxygen
@var xv::routes::process_terminal_foreground
@brief Return the foreground process group for the caller's controlling terminal, or a negative
error.
```

<a id="process-process-wait-08af3c3a2"></a>
#### `xv::routes::process_wait`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L51)

```doxygen
@var xv::routes::process_wait
@brief Reap a child and optionally write its plain exit status to a caller user address. Returns
the child PID or -1.
```

<a id="process-process-wait-for-child-62b26362f"></a>
#### `xv::routes::process_wait_for_child`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L52)

```doxygen
@var xv::routes::process_wait_for_child
@brief Wait for a selected child event and optionally write POSIX-style encoded status. Returns
the PID, zero for a nonblocking wait without an event, or -1.
```

<a id="process-process-wait-for-generation-1beda7b37"></a>
#### `xv::routes::process_wait_for_generation`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L53)

```doxygen
@var xv::routes::process_wait_for_generation
@brief Subscribe to generation changes before comparing with the observed value. Use an absolute
monotonic millisecond deadline or ~0UL for no deadline. Recheck the generation on return.
```

<a id="process-process-wait-locked-until-0aed0056b"></a>
#### `xv::routes::process_wait_locked_until`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L54)

```doxygen
@var xv::routes::process_wait_locked_until
@brief Watch a channel before releasing the caller's held lock. Return with that lock reacquired
after wakeup, interruption or the absolute monotonic millisecond deadline. Recheck the condition
on return.
```

<a id="process-process-wait-word-4ee58fd9d"></a>
#### `xv::routes::process_wait_word`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L55)

```doxygen
@var xv::routes::process_wait_word
@brief Wait in the caller's thread group while an aligned user word equals the expected value.
The deadline is absolute monotonic milliseconds, with zero meaning no timeout.
```

<a id="process-process-wake-word-3c563e0b8"></a>
#### `xv::routes::process_wake_word`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L56)

```doxygen
@var xv::routes::process_wake_word
@brief Wake up to the requested number of waiters on an aligned user word in the caller's thread
group. Returns the number woken or a negative errno value.
```

<a id="process-process-wakeup-97686070c"></a>
#### `xv::routes::process_wakeup`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L57)

```doxygen
@var xv::routes::process_wakeup
@brief Wake tasks waiting on the channel and notify its polling subscriptions.
```

<a id="process-process-wakeup-one-bbd2e7443"></a>
#### `xv::routes::process_wakeup_one`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L58)

```doxygen
@var xv::routes::process_wakeup_one
@brief Wake at most one sleeping task on the channel and notify its polling subscriptions.
```

<a id="process-process-task-id-0b6c3e2e7"></a>
#### `xv::routes::process_task_id`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L59)

```doxygen
@var xv::routes::process_task_id
@brief Return the user PID of the current execution context. Requires a current task.
```

<a id="process-process-task-is-killed-b86f5bacd"></a>
#### `xv::routes::process_task_is_killed`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L60)

```doxygen
@var xv::routes::process_task_is_killed
@brief Check whether the current task should stop its current operation for signals, legacy
kill, exec or group exit.
```

<a id="process-process-task-kernel-stack-57654a9f4"></a>
#### `xv::routes::process_task_kernel_stack`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L61)

```doxygen
@var xv::routes::process_task_kernel_stack
@brief Return the kernel stack base of the current task. Requires a current task.
```

<a id="process-process-task-mark-filesystem-worker-aa7f5bbea"></a>
#### `xv::routes::process_task_mark_filesystem_worker`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L62)

```doxygen
@var xv::routes::process_task_mark_filesystem_worker
@brief Mark the current task as a filesystem worker.
```

<a id="process-process-task-request-kill-621764c9c"></a>
#### `xv::routes::process_task_request_kill`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L63)

```doxygen
@var xv::routes::process_task_request_kill
@brief Set the current task's legacy kill flag.
```

<a id="process-process-task-signal-action-34dff2e32"></a>
#### `xv::routes::process_task_signal_action`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L64)

```doxygen
@var xv::routes::process_task_signal_action
@brief Query or update the current process's user signal action using caller user addresses.
```

<a id="process-process-task-signal-mask-8b9aa532f"></a>
#### `xv::routes::process_task_signal_mask`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L65)

```doxygen
@var xv::routes::process_task_signal_mask
@brief Read or update the current thread's signal mask using caller user addresses.
```

<a id="process-process-task-signal-pending-7bf5b3700"></a>
#### `xv::routes::process_task_signal_pending`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L66)

```doxygen
@var xv::routes::process_task_signal_pending
@brief Copy the blocked pending signal mask to a caller user address.
```

<a id="process-process-task-signal-return-f4d71a0ca"></a>
#### `xv::routes::process_task_signal_return`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L67)

```doxygen
@var xv::routes::process_task_signal_return
@brief Validate the signal frame and restore the current task's saved user registers.
```

<a id="process-process-task-signal-suspend-ac7ece301"></a>
#### `xv::routes::process_task_signal_suspend`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L68)

```doxygen
@var xv::routes::process_task_signal_suspend
@brief Temporarily replace the current thread's mask and suspend it for signal delivery.
```

<a id="process-process-task-termination-status-2c8a7d152"></a>
#### `xv::routes::process_task_termination_status`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L69)

```doxygen
@var xv::routes::process_task_termination_status
@brief Read the plain termination status and optionally write the selected signal through a
kernel pointer.
```

<a id="process-process-task-thread-id-11244f1b2"></a>
#### `xv::routes::process_task_thread_id`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L70)

```doxygen
@var xv::routes::process_task_thread_id
@brief Return the execution identifier of the current task. Requires a current task.
```

<a id="process-process-task-trap-frame-address-1ad39889c"></a>
#### `xv::routes::process_task_trap_frame_address`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L71)

```doxygen
@var xv::routes::process_task_trap_frame_address
@brief Return the caller's user virtual trap frame address.
```

<a id="process-process-credentials-snapshot-6398b0741"></a>
#### `xv::routes::process_credentials_snapshot`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L72)

```doxygen
@var xv::routes::process_credentials_snapshot
@brief Return a synchronized credential value snapshot, or default credentials without a current
user task.
```

<a id="process-process-credentials-set-uid-61dcd6aaa"></a>
#### `xv::routes::process_credentials_set_uid`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L73)

```doxygen
@var xv::routes::process_credentials_set_uid
@brief Set the current group's effective UID and optionally real and saved UIDs. Returns zero or
-1.
```

<a id="process-process-credentials-set-gid-cc780d8d7"></a>
#### `xv::routes::process_credentials_set_gid`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L74)

```doxygen
@var xv::routes::process_credentials_set_gid
@brief Set the current group's effective GID and optionally real and saved GIDs. Returns zero or
-1.
```

<a id="process-process-credentials-set-mask-0951cb984"></a>
#### `xv::routes::process_credentials_set_mask`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L75)

```doxygen
@var xv::routes::process_credentials_set_mask
@brief Replace the current group's file creation mask and return its old value.
```

<a id="process-process-credentials-set-groups-464c493e9"></a>
#### `xv::routes::process_credentials_set_groups`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L76)

```doxygen
@var xv::routes::process_credentials_set_groups
@brief Replace the current group's supplementary GIDs using a kernel array, subject to root
permissions and ABI limits.
```

<a id="process-process-task-pin-cpu-9a032f3f4"></a>
#### `xv::routes::process_task_pin_cpu`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L77)

```doxygen
@var xv::routes::process_task_pin_cpu
@brief Set scheduler affinity for the current task using a valid hart index. Returns zero or -1.
```

<a id="process-process-task-begin-system-call-6d03472cd"></a>
#### `xv::routes::process_task_begin_system_call`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L78)

```doxygen
@var xv::routes::process_task_begin_system_call
@brief Reset signal restart bookkeeping before dispatching the current syscall.
```

<a id="process-process-task-finish-system-call-0b2607968"></a>
#### `xv::routes::process_task_finish_system_call`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L79)

```doxygen
@var xv::routes::process_task_finish_system_call
@brief Resolve the current syscall result, including signal interruption and restart when the
syscall flags allow it.
```

<a id="process-process-task-stop-requested-113a9ca0e"></a>
#### `xv::routes::process_task_stop_requested`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L80)

```doxygen
@var xv::routes::process_task_stop_requested
@brief Check for a job-control stop applicable to the current task.
```

<a id="process-process-task-debug-name-ded0c7d47"></a>
#### `xv::routes::process_task_debug_name`

[Source](../../../kernel/services/process/boundary/route_contracts.inc#L81)

```doxygen
@var xv::routes::process_task_debug_name
@brief Borrow the current task's debug name. The caller must copy it before the task lifetime
ends.
```

### `boundary/scheduler_requests.cppm`

<a id="process-scheduler-c0c4cf859"></a>
#### `Scheduler`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L9)

```doxygen
@brief In-process scheduler receiver contract used by the lifecycle and wait services.
```

<a id="process-name-9d257a365"></a>
#### `xv::process::Scheduler::name`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L15)

```doxygen
@fn virtual const char *xv::process::Scheduler::name() const = 0
@brief Return the stable scheduler name for diagnostics.
```

<a id="process-run-d5ef2d66a"></a>
#### `xv::process::Scheduler::run`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L16)

```doxygen
@fn [[noreturn]] virtual void xv::process::Scheduler::run() = 0
@brief Run the scheduler loop on the calling hart.
```

<a id="process-suspend-cb37ca7da"></a>
#### `xv::process::Scheduler::suspend`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L18)

```doxygen
@fn virtual void xv::process::Scheduler::suspend() = 0
@brief Suspend the current task. Call with its process lock held, interrupts disabled and no
other locks held.
```

<a id="process-yield-7f8f84270"></a>
#### `xv::process::Scheduler::yield`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L19)

```doxygen
@fn virtual void xv::process::Scheduler::yield() = 0
@brief Offer the scheduler a voluntary context switch from the running task.
```

<a id="process-make-runnable-90b73dc58"></a>
#### `xv::process::Scheduler::make_runnable`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L21)

```doxygen
@fn virtual void xv::process::Scheduler::make_runnable(Process &process) = 0
@brief Publish exactly one runnable queue entry while holding the supplied process lock.
```

<a id="process-timer-tick-397712d97"></a>
#### `xv::process::Scheduler::timer_tick`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L24)

```doxygen
@fn virtual bool xv::process::Scheduler::timer_tick()
@brief Run the local timer hook with interrupts disabled. Returns whether a context switch
should be considered.
```

<a id="process-schedulerrequests-2e6259e9e"></a>
#### `SchedulerRequests`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L34)

```doxygen
@brief Borrowed callbacks for making a task runnable and suspending the current task.
```

<a id="process-schedulerrequests-86a2a43d6"></a>
#### `xv::process::SchedulerRequests::SchedulerRequests`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L36)

```doxygen
@fn constexpr xv::process::SchedulerRequests::SchedulerRequests(Scheduler &receiver)
@brief Bind both requests to a receiver that must outlive the request bundle.
```

<a id="process-schedulerrequests-c30ecdd75"></a>
#### `xv::process::SchedulerRequests::SchedulerRequests`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L46)

```doxygen
@fn constexpr xv::process::SchedulerRequests::SchedulerRequests(xv::routes::BoundRequest<Process &> enqueue, xv::routes::BoundRequest<> wait)
@brief Use an explicitly bound enqueue and suspend endpoint.
```

<a id="process-make-runnable-567693359"></a>
#### `make_runnable`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L52)

```doxygen
@brief Publish a runnable task while holding its process lock.
```

<a id="process-suspend-1484ce203"></a>
#### `suspend`

[Source](../../../kernel/services/process/boundary/scheduler_requests.cppm#L53)

```doxygen
@brief Return control to the scheduler with the current task lock held and interrupts
disabled.
```

### `boundary/signal.h`

<a id="process-sighup-9b0f44f1f"></a>
#### `SIGHUP`

[Source](../../../kernel/services/process/boundary/signal.h#L3)

```doxygen
@brief Terminal hangup signal.
```

<a id="process-sigint-2a3f68178"></a>
#### `SIGINT`

[Source](../../../kernel/services/process/boundary/signal.h#L4)

```doxygen
@brief Interactive interrupt signal.
```

<a id="process-sigbus-8d37fc06d"></a>
#### `SIGBUS`

[Source](../../../kernel/services/process/boundary/signal.h#L5)

```doxygen
@brief Bus error signal.
```

<a id="process-sigkill-9af95f1d8"></a>
#### `SIGKILL`

[Source](../../../kernel/services/process/boundary/signal.h#L6)

```doxygen
@brief Uncatchable and unblockable termination signal.
```

<a id="process-sigusr1-c18360639"></a>
#### `SIGUSR1`

[Source](../../../kernel/services/process/boundary/signal.h#L7)

```doxygen
@brief First user-defined signal.
```

<a id="process-sigsegv-d6d798c0a"></a>
#### `SIGSEGV`

[Source](../../../kernel/services/process/boundary/signal.h#L8)

```doxygen
@brief Invalid memory access signal.
```

<a id="process-sigusr2-851e18bd2"></a>
#### `SIGUSR2`

[Source](../../../kernel/services/process/boundary/signal.h#L9)

```doxygen
@brief Second user-defined signal.
```

<a id="process-sigpipe-28d02ad76"></a>
#### `SIGPIPE`

[Source](../../../kernel/services/process/boundary/signal.h#L10)

```doxygen
@brief Write to a pipe or socket whose peer can no longer read.
```

<a id="process-sigterm-1bcc64909"></a>
#### `SIGTERM`

[Source](../../../kernel/services/process/boundary/signal.h#L11)

```doxygen
@brief Termination request signal.
```

<a id="process-sigchld-728c5c701"></a>
#### `SIGCHLD`

[Source](../../../kernel/services/process/boundary/signal.h#L12)

```doxygen
@brief Notification that a child changed its reportable state.
```

<a id="process-sigcont-aff49e37a"></a>
#### `SIGCONT`

[Source](../../../kernel/services/process/boundary/signal.h#L13)

```doxygen
@brief Continue a stopped process group.
```

<a id="process-sigstop-d4546c32f"></a>
#### `SIGSTOP`

[Source](../../../kernel/services/process/boundary/signal.h#L14)

```doxygen
@brief Uncatchable and unblockable job-control stop.
```

<a id="process-sigtstp-ff4e60506"></a>
#### `SIGTSTP`

[Source](../../../kernel/services/process/boundary/signal.h#L15)

```doxygen
@brief Interactive job-control stop.
```

<a id="process-sigttin-da3395ced"></a>
#### `SIGTTIN`

[Source](../../../kernel/services/process/boundary/signal.h#L16)

```doxygen
@brief Job-control signal for a background terminal read.
```

<a id="process-signal-exit-status-731aae7b7"></a>
#### `SIGNAL_EXIT_STATUS`

[Source](../../../kernel/services/process/boundary/signal.h#L19)

```doxygen
@brief Convert a terminating signal to the legacy plain wait status.
```

<a id="process-signal-default-0870327ad"></a>
#### `SIGNAL_DEFAULT`

[Source](../../../kernel/services/process/boundary/signal.h#L21)

```doxygen
@brief Use the kernel's default disposition for a signal.
```

<a id="process-signal-ignore-acc8adc17"></a>
#### `SIGNAL_IGNORE`

[Source](../../../kernel/services/process/boundary/signal.h#L22)

```doxygen
@brief Discard delivery of a signal that supports ignoring.
```

### `boundary/signal_abi.h`

<a id="process-sigset-t-acf9f1093"></a>
#### `sigset_t`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L5)

```doxygen
@brief Signal mask whose bit n represents signal n.
```

<a id="process-sig-atomic-t-2ce5216b1"></a>
#### `sig_atomic_t`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L6)

```doxygen
@brief Integer type exposed by the signal ABI for handler-visible state.
```

<a id="process-sighandler-t-6e43d6b15"></a>
#### `sighandler_t`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L7)

```doxygen
@brief User signal handler receiving the delivered signal number.
```

<a id="process-sig-dfl-00a23da8d"></a>
#### `SIG_DFL`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L8)

```doxygen
@brief Handler sentinel selecting the default disposition.
```

<a id="process-sig-ign-599b277dc"></a>
#### `SIG_IGN`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L9)

```doxygen
@brief Handler sentinel selecting the ignore disposition.
```

<a id="process-sig-err-0c3d489fa"></a>
#### `SIG_ERR`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L10)

```doxygen
@brief Sentinel used by signal wrapper APIs for failure.
```

<a id="process-sig-block-bd0a2d9d5"></a>
#### `SIG_BLOCK`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L11)

```doxygen
@brief Add the supplied bits to the blocked set.
```

<a id="process-sig-unblock-006d2d845"></a>
#### `SIG_UNBLOCK`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L12)

```doxygen
@brief Remove the supplied bits from the blocked set.
```

<a id="process-sig-setmask-3c46e14a4"></a>
#### `SIG_SETMASK`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L13)

```doxygen
@brief Replace the thread's blocked mask.
```

<a id="process-sa-nodefer-1f1eea3c9"></a>
#### `SA_NODEFER`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L14)

```doxygen
@brief Allow the handler's signal to remain unblocked unless the supplied mask blocks it.
```

<a id="process-sa-resethand-fe5ae7b75"></a>
#### `SA_RESETHAND`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L15)

```doxygen
@brief Restore the default disposition after selecting the handler once.
```

<a id="process-sa-restart-267301a40"></a>
#### `SA_RESTART`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L16)

```doxygen
@brief Allow eligible interrupted system calls to restart.
```

<a id="process-sigaction-1571a1896"></a>
#### `sigaction`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L17)

```doxygen
@brief User ABI for a signal handler, handler-time mask and behavior flags.
```

<a id="process-eintr-a09ff314d"></a>
#### `EINTR`

[Source](../../../kernel/services/process/boundary/signal_abi.h#L24)

```doxygen
@brief Interruption error used when a syscall returns because a signal was delivered.
```

### `boundary/status.h`

<a id="process-processinfo-7672fc40f"></a>
#### `ProcessInfo`

[Source](../../../kernel/services/process/boundary/status.h#L5)

```doxygen
@brief Value snapshot of a process leader for process listing and procfs. Contains no borrowed
kernel pointers.
```

<a id="process-threadinfo-cf225bd7b"></a>
#### `ThreadInfo`

[Source](../../../kernel/services/process/boundary/status.h#L14)

```doxygen
@brief Value snapshot of one execution context for thread listing, including cumulative
scheduler ticks.
```

<a id="process-credentialstate-6774b0a45"></a>
#### `CredentialState`

[Source](../../../kernel/services/process/boundary/status.h#L21)

```doxygen
@brief Value snapshot of a process group credential set. Only the first group_count entries in
groups are valid.
```

<a id="process-execfield-8177caa84"></a>
#### `ExecField`

[Source](../../../kernel/services/process/boundary/status.h#L30)

```doxygen
@brief Executable snapshot field selector. CommandLine and Environment use NUL-separated
entries, and Executable is the image path.
```

<a id="process-cpu-8c035ffee"></a>
#### `Cpu`

[Source](../../../kernel/services/process/boundary/status.h#L35)

```doxygen
@brief Per-hart counters for user, system and idle timer ticks and external interrupts.
```

<a id="process-system-813071c42"></a>
#### `System`

[Source](../../../kernel/services/process/boundary/status.h#L40)

```doxygen
@brief System-wide counts of scheduler dispatches and created user execution contexts.
```

### `boundary/wait.h`

<a id="process-waithandle-d3a6146a0"></a>
#### `WaitHandle`

[Source](../../../kernel/services/process/boundary/wait.h#L5)

```doxygen
@brief Opaque reference to a poll wait opened through the process routes.
@details The calling task owns the handle and must close a successful open exactly once. The
token is invalid after close.
```

<a id="process-operator-bool-6f331fb1e"></a>
#### `xv::process::WaitHandle::operator bool`

[Source](../../../kernel/services/process/boundary/wait.h#L8)

```doxygen
@fn explicit constexpr xv::process::WaitHandle::operator bool() const
@brief Return true when the open operation produced a handle.
```

### `boundary/wait_status.h`

<a id="process-wnohang-37ec7405d"></a>
#### `WNOHANG`

[Source](../../../kernel/services/process/boundary/wait_status.h#L4)

```doxygen
@brief Return zero when matching children exist but have no reportable event.
```

<a id="process-wuntraced-0615c834b"></a>
#### `WUNTRACED`

[Source](../../../kernel/services/process/boundary/wait_status.h#L5)

```doxygen
@brief Include pending child stop events in the wait result.
```

<a id="process-wcontinued-e46621743"></a>
#### `WCONTINUED`

[Source](../../../kernel/services/process/boundary/wait_status.h#L6)

```doxygen
@brief Include pending child continue events in the wait result.
```

<a id="process-wifexited-91933e569"></a>
#### `WIFEXITED`

[Source](../../../kernel/services/process/boundary/wait_status.h#L7)

```doxygen
@brief Test whether an encoded wait status represents normal exit.
```

<a id="process-wexitstatus-853a5bcde"></a>
#### `WEXITSTATUS`

[Source](../../../kernel/services/process/boundary/wait_status.h#L8)

```doxygen
@brief Get the low eight exit-status bits. Use only after WIFEXITED succeeds.
```

<a id="process-wifstopped-fdfbca43b"></a>
#### `WIFSTOPPED`

[Source](../../../kernel/services/process/boundary/wait_status.h#L9)

```doxygen
@brief Test whether an encoded wait status represents a stopped child.
```

<a id="process-wstopsig-3639b17e4"></a>
#### `WSTOPSIG`

[Source](../../../kernel/services/process/boundary/wait_status.h#L10)

```doxygen
@brief Extract the stop signal. Use only after WIFSTOPPED succeeds.
```

<a id="process-wifcontinued-ef1c1ab40"></a>
#### `WIFCONTINUED`

[Source](../../../kernel/services/process/boundary/wait_status.h#L11)

```doxygen
@brief Test whether an encoded wait status represents a continued child.
```

<a id="process-wifsignaled-51f141851"></a>
#### `WIFSIGNALED`

[Source](../../../kernel/services/process/boundary/wait_status.h#L12)

```doxygen
@brief Test whether a child terminated from a signal.
```

<a id="process-wtermsig-64fa3950b"></a>
#### `WTERMSIG`

[Source](../../../kernel/services/process/boundary/wait_status.h#L13)

```doxygen
@brief Extract the termination signal. Use only after WIFSIGNALED succeeds.
```

## Address-space synchronization

### `modules/address_space/internal/api.cppm`

<a id="process-synchronize-address-space-4737a937c"></a>
#### `xv::process::synchronize_address_space`

[Source](../../../kernel/services/process/modules/address_space/internal/api.cppm#L8)

```doxygen
@fn bool xv::process::synchronize_address_space(const xv::memory::AddressSpace &)
@brief Quiesce file translations if the current task uses the supplied address space. Returns
false when that operation would wait with interrupts disabled.
```

<a id="process-wake-address-space-cbf9c1bf8"></a>
#### `xv::process::wake_address_space`

[Source](../../../kernel/services/process/modules/address_space/internal/api.cppm#L9)

```doxygen
@fn void xv::process::wake_address_space(const xv::memory::AddressSpace &)
@brief Notify tasks waiting for the address space to become eligible for user entry. A call
without a current task has no effect.
```

<a id="process-wait-address-space-245d9db5a"></a>
#### `xv::process::wait_address_space`

[Source](../../../kernel/services/process/modules/address_space/internal/api.cppm#L10)

```doxygen
@fn void xv::process::wait_address_space(const xv::memory::AddressSpace &)
@brief Wait briefly while user entry is disallowed for this address space. The caller must retry
its user-entry check.
```

<a id="process-leave-user-mappings-fbf2019e5"></a>
#### `xv::process::leave_user_mappings`

[Source](../../../kernel/services/process/modules/address_space/internal/api.cppm#L11)

```doxygen
@fn void xv::process::leave_user_mappings()
@brief Mark the calling hart as no longer using user translations and notify any epoch waiters.
Call on entry from user mode before enabling interrupts.
```

<a id="process-enter-user-mappings-3263a6b28"></a>
#### `xv::process::enter_user_mappings`

[Source](../../../kernel/services/process/modules/address_space/internal/api.cppm#L12)

```doxygen
@fn void xv::process::enter_user_mappings()
@brief Refresh and publish the calling hart's user translations before returning to userspace.
The final epoch check runs with interrupts disabled.
```

<a id="process-synchronize-file-mappings-fd5523c1c"></a>
#### `xv::process::synchronize_file_mappings`

[Source](../../../kernel/services/process/modules/address_space/internal/api.cppm#L13)

```doxygen
@fn void xv::process::synchronize_file_mappings()
@brief Publish a new translation epoch and wait for harts that still use the old epoch to leave
it. The caller publishes the backing change first and must be able to wait.
```

## Architecture and execution

### `modules/arch/internal/api.cppm`

<a id="process-cpu-statistics-0f9629832"></a>
#### `xv::process::cpu_statistics`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L17)

```doxygen
@fn bool xv::process::cpu_statistics(unsigned cpu, CpuStatistics &result)
@brief Copy the user, system, idle and interrupt counters for a hart. Returns false if the hart
index is out of range.
```

<a id="process-system-statistics-6da719ed0"></a>
#### `xv::process::system_statistics`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L18)

```doxygen
@fn SystemStatistics xv::process::system_statistics()
@brief Snapshot the global dispatch and process creation counters.
```

<a id="process-account-timer-c8afa39d3"></a>
#### `xv::process::account_timer`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L19)

```doxygen
@fn void xv::process::account_timer(bool from_user)
@brief Account a tick to the calling hart based on whether it interrupted user execution, kernel
execution or idle.
```

<a id="process-account-external-interrupt-9cf7888dc"></a>
#### `xv::process::account_external_interrupt`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L20)

```doxygen
@fn void xv::process::account_external_interrupt()
@brief Increment the calling hart's external interrupt counter.
```

<a id="process-account-dispatch-f5316ba7f"></a>
#### `xv::process::account_dispatch`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L21)

```doxygen
@fn void xv::process::account_dispatch()
@brief Record a task dispatch in global accounting.
```

<a id="process-wire-execution-routes-c50d98d46"></a>
#### `xv::process::wire_execution_routes`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L22)

```doxygen
@fn void xv::process::wire_execution_routes()
@brief Bind execution, trap-frame and syscall register routes during boot.
```

<a id="process-cpu-id-d1b899638"></a>
#### `xv::process::cpu_id`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L24)

```doxygen
@fn int xv::process::cpu_id()
@brief Return the calling hart's index. Interrupts must be disabled to prevent migration.
```

<a id="process-current-f902f0c6d"></a>
#### `xv::process::current`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L25)

```doxygen
@fn Process *xv::process::current()
@brief Return the task running on the calling hart, or nullptr when idle. The lookup masks
interrupts briefly and returns a borrowed pointer.
```

<a id="process-account-created-59288d8cc"></a>
#### `xv::process::account_created`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L28)

```doxygen
@fn void xv::process::account_created()
@brief Increment the global count after a new user execution context is published.
```

<a id="process-first-return-112e9d1c0"></a>
#### `xv::process::first_return`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L29)

```doxygen
@fn void xv::process::first_return()
@brief Enter the user return path on first dispatch. The first invocation loads the boot
userspace image.
@pre The scheduler enters with the process lock held.
```

<a id="process-make-execution-runnable-6818e23b2"></a>
#### `xv::process::make_execution_runnable`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L30)

```doxygen
@fn void xv::process::make_execution_runnable(Process &process)
@brief Publish a task to the scheduler. The caller holds the process lock and has made the task
eligible to run.
```

<a id="process-suspend-execution-72f503a8f"></a>
#### `xv::process::suspend_execution`

[Source](../../../kernel/services/process/modules/arch/internal/api.cppm#L31)

```doxygen
@fn void xv::process::suspend_execution()
@brief Switch the current task back to its hart's scheduler context. The caller holds the
process lock as its only spin lock with interrupts disabled.
@pre The caller has transitioned the task out of the running state.
```

### `modules/arch/cpu.cppm`

<a id="process-cpustate-626bbeb3f"></a>
#### `CpuState`

[Source](../../../kernel/services/process/modules/arch/cpu.cppm#L12)

```doxygen
@brief Per-hart scheduler context and current-task slot. Access local state with interrupts
disabled.
```

<a id="process-current-cpu-f1ae1cc86"></a>
#### `xv::process::current_cpu`

[Source](../../../kernel/services/process/modules/arch/cpu.cppm#L18)

```doxygen
@fn CpuState *xv::process::current_cpu()
@brief Borrow the calling hart's CPU state. Interrupts must remain disabled for the duration of
the borrow.
```

<a id="process-cpu-at-69aceec33"></a>
#### `xv::process::cpu_at`

[Source](../../../kernel/services/process/modules/arch/cpu.cppm#L19)

```doxygen
@fn CpuState *xv::process::cpu_at(int index)
@brief Borrow the CPU state at a validated hart index. The caller provides any synchronization
required for remote-hart access.
```

<a id="process-pin-scheduling-task-932689249"></a>
#### `xv::process::detail::pin_scheduling_task`

[Source](../../../kernel/services/process/modules/arch/cpu.cppm#L24)

```doxygen
@fn void xv::process::detail::pin_scheduling_task(xv::scheduling::Task &task, int hart)
@brief Request scheduler affinity for a registered task using a validated hart index.
```

### `modules/arch/registers.cppm`

<a id="process-context-77f0e8754"></a>
#### `Context`

[Source](../../../kernel/services/process/modules/arch/registers.cppm#L5)

```doxygen
@brief Callee-saved RISC-V context shared with swtch.S. Field order and offsets form an assembly
ABI.
```

<a id="process-trapframe-0032b80e8"></a>
#### `TrapFrame`

[Source](../../../kernel/services/process/modules/arch/registers.cppm#L25)

```doxygen
@brief Full user register image and trampoline return metadata. The trap entry and return
assembly depend on the exact layout.
```

<a id="process-swtch-f48d6855f"></a>
#### `xv::process::swtch`

[Source](../../../kernel/services/process/modules/arch/registers.cppm#L72)

```doxygen
@fn void xv::process::swtch(Context *old_context, Context *new_context)
@brief Save the executing kernel context and restore the target context. Both records must
remain live across the switch.
```

## Credentials

### `modules/credentials/policy.cppm`

<a id="process-credentials-f12214e5b"></a>
#### `Credentials`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L10)

```doxygen
@brief Thread-group credentials shared by all user execution contexts.
@details Each operation serializes access to the credential state. A snapshot is a value copy
and may be used without holding the credentials lock.
```

<a id="process-snapshot-91605e3a2"></a>
#### `xv::process::Credentials::snapshot`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L14)

```doxygen
@fn CredentialState xv::process::Credentials::snapshot() const
@brief Copy the current real, effective and saved IDs, groups and file creation mask under the
credential lock.
```

<a id="process-inherit-e461a6eea"></a>
#### `xv::process::Credentials::inherit`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L16)

```doxygen
@fn void xv::process::Credentials::inherit(const Credentials &parent)
@brief Replace this credential state with a snapshot of the parent. Locks the parent and child
at separate times.
```

<a id="process-set-uid-7129ca194"></a>
#### `xv::process::Credentials::set_uid`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L18)

```doxygen
@fn int xv::process::Credentials::set_uid(unsigned value, bool effective_only = false)
@brief Set the effective UID. Root can also change the real and saved IDs when effective_only
is false.
@return Zero on success or -1 for invalid input or insufficient privileges.
```

<a id="process-set-gid-6de91f06a"></a>
#### `xv::process::Credentials::set_gid`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L26)

```doxygen
@fn int xv::process::Credentials::set_gid(unsigned value, bool effective_only = false)
@brief Set the effective GID. Root can also change the real and saved IDs when effective_only
is false.
@return Zero on success or -1 for invalid input or insufficient privileges.
```

<a id="process-set-groups-e407d355e"></a>
#### `xv::process::Credentials::set_groups`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L34)

```doxygen
@fn int xv::process::Credentials::set_groups(const unsigned *groups, unsigned count)
@brief Replace the supplementary groups from a borrowed kernel array. Requires effective UID
zero and at most sixteen valid IDs.
@return Zero on success or -1 for invalid input or insufficient privileges.
```

<a id="process-apply-exec-a7a299148"></a>
#### `xv::process::Credentials::apply_exec`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L44)

```doxygen
@fn void xv::process::Credentials::apply_exec(unsigned uid, unsigned gid, unsigned mode)
@brief Apply set-user-ID and set-group-ID bits from the executable mode, then refresh the
saved IDs.
```

<a id="process-set-mask-7c8ea4484"></a>
#### `xv::process::Credentials::set_mask`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L51)

```doxygen
@fn unsigned xv::process::Credentials::set_mask(unsigned mask)
@brief Set the file creation mask using the low nine permission bits and return the previous
mask.
```

<a id="process-may-signal-0b673283d"></a>
#### `xv::process::Credentials::may_signal`

[Source](../../../kernel/services/process/modules/credentials/policy.cppm#L53)

```doxygen
@fn static bool xv::process::Credentials::may_signal(const CredentialState &sender, const CredentialState &target)
@brief Check whether the sender is root or has a real or effective UID matching the target's
real or saved UID.
```

## Executable loading

### `modules/exec/internal/api.cppm`

<a id="process-executableloader-793107315"></a>
#### `ExecutableLoader`

[Source](../../../kernel/services/process/modules/exec/internal/api.cppm#L10)

```doxygen
@brief Contract for replacing a task image from a filesystem executable or a boot memory buffer.
```

<a id="process-name-5df5afda5"></a>
#### `xv::process::ExecutableLoader::name`

[Source](../../../kernel/services/process/modules/exec/internal/api.cppm#L16)

```doxygen
@fn virtual const char *xv::process::ExecutableLoader::name() const = 0
@brief Return a borrowed, static name for this loader.
```

<a id="process-load-f2bfeb172"></a>
#### `xv::process::ExecutableLoader::load`

[Source](../../../kernel/services/process/modules/exec/internal/api.cppm#L19)

```doxygen
@fn virtual int xv::process::ExecutableLoader::load(Process &process, const char *path, char *const *arguments, char *const *environment) = 0
@brief Load a filesystem executable and commit the new user image on success.
@param process Current task whose image will be replaced.
@param path Kernel path to the executable relative to the task filesystem context.
@param arguments Null-terminated array of kernel argument strings.
@param environment Null-terminated array of kernel environment strings, or nullptr.
@return The new argument count, or a negative result with the old image and registers
preserved.
```

<a id="process-load-memory-f874e314f"></a>
#### `xv::process::ExecutableLoader::load_memory`

[Source](../../../kernel/services/process/modules/exec/internal/api.cppm#L22)

```doxygen
@fn virtual int xv::process::ExecutableLoader::load_memory(Process &process, const void *bytes, unsigned long length, const char *path, char *const *arguments, char *const *environment) = 0
@brief Load an executable from a caller-owned buffer without opening a filesystem object.
@param process Current task whose image will be replaced.
@param bytes Buffer containing the executable.
@param length Number of bytes in the borrowed buffer.
@param path Diagnostic name recorded in the executable snapshot.
@param arguments Null-terminated array of kernel argument strings.
@param environment Null-terminated array of kernel environment strings, or nullptr.
@return The new argument count, or a negative result with the old image preserved.
```

<a id="process-executable-loader-8dc4f4e84"></a>
#### `xv::process::executable_loader`

[Source](../../../kernel/services/process/modules/exec/internal/api.cppm#L32)

```doxygen
@fn ExecutableLoader &xv::process::executable_loader()
@brief Borrow the configured executable loader for the lifetime of the kernel.
```

<a id="process-execute-372173749"></a>
#### `xv::process::execute`

[Source](../../../kernel/services/process/modules/exec/internal/api.cppm#L33)

```doxygen
@fn int xv::process::execute(const char *path, char *const *arguments, char *const *environment = nullptr)
@brief Load the supplied path into the current task using the configured loader. Returns the
argument count or a negative error.
```

### `modules/exec/elf_format.cppm`

<a id="process-elfhdr-ff5a2a8bf"></a>
#### `elfhdr`

[Source](../../../kernel/services/process/modules/exec/elf_format.cppm#L10)

```doxygen
@brief On-disk ELF64 file header fields used when validating a candidate executable image.
```

<a id="process-proghdr-144912d6e"></a>
#### `proghdr`

[Source](../../../kernel/services/process/modules/exec/elf_format.cppm#L30)

```doxygen
@brief On-disk ELF64 program header describing a file segment and its virtual mapping.
```

### `modules/exec/elf_loader.cppm`

<a id="process-elfloader-9e4d3b2d0"></a>
#### `ElfLoader`

[Source](../../../kernel/services/process/modules/exec/elf_loader.cppm#L7)

```doxygen
@brief ELF64 implementation of ExecutableLoader for filesystem and boot images.
```

<a id="process-name-359e516de"></a>
#### `xv::process::ElfLoader::name`

[Source](../../../kernel/services/process/modules/exec/elf_loader.cppm#L13)

```doxygen
@fn const char *xv::process::ElfLoader::name() const override
@brief Return the static format name ELF64.
```

<a id="process-load-e6dbd6f4d"></a>
#### `xv::process::ElfLoader::load`

[Source](../../../kernel/services/process/modules/exec/elf_loader.cppm#L18)

```doxygen
@fn int xv::process::ElfLoader::load(Process &process, const char *path, char *const *arguments, char *const *environment) override
@brief Implement the filesystem image contract of ExecutableLoader::load().
```

<a id="process-load-memory-84a204ae6"></a>
#### `xv::process::ElfLoader::load_memory`

[Source](../../../kernel/services/process/modules/exec/elf_loader.cppm#L21)

```doxygen
@fn int xv::process::ElfLoader::load_memory(Process &process, const void *bytes, unsigned long length, const char *path, char *const *arguments, char *const *environment) override
@brief Implement the boot-buffer contract of ExecutableLoader::load_memory().
```

### `modules/exec/snapshot.cppm`

<a id="process-snapshot-4aff10298"></a>
#### `Snapshot`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L12)

```doxygen
@brief Reference-counted copy of executable metadata.
@details Stores the path and flat, NUL-delimited argument and environment strings in
kernel-owned pages. Copies share the immutable pages until the last owner releases them.
```

<a id="process-sink-b4d86f1ad"></a>
#### `Sink`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L16)

```doxygen
@brief Callback that consumes a byte span. False stops the copy and reports failure.
```

<a id="process-swap-0ad9f0c7c"></a>
#### `xv::exec::Snapshot::swap`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L23)

```doxygen
@fn void xv::exec::Snapshot::swap(Snapshot &other)
@brief Exchange snapshot ownership without changing reference counts.
```

<a id="process-inherit-1ffaf96b2"></a>
#### `xv::exec::Snapshot::inherit`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L30)

```doxygen
@fn void xv::exec::Snapshot::inherit(const Snapshot &source)
@brief Share the managed character string with the source. The caller must keep the source stable while taking the
reference.
```

<a id="process-reset-c8596197c"></a>
#### `xv::exec::Snapshot::reset`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L42)

```doxygen
@fn void xv::exec::Snapshot::reset()
@brief Drop this reference and release the backing pages when the final owner drops them.
```

<a id="process-prepare-92c5bbf0b"></a>
#### `xv::exec::Snapshot::prepare`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L49)

```doxygen
@fn bool xv::exec::Snapshot::prepare(const char *path, char *const *arguments, char *const *environment)
@brief Build an immutable snapshot and publish it only after completing every copy.
@param path NUL-terminated kernel path.
@param arguments Null-terminated argument list, or nullptr.
@param environment Null-terminated environment list, or nullptr.
@return True if the new metadata replaced the old snapshot. False leaves the prior value
intact.
```

<a id="process-copy-a502b8946"></a>
#### `xv::exec::Snapshot::copy`

[Source](../../../kernel/services/process/modules/exec/snapshot.cppm#L72)

```doxygen
@fn bool xv::exec::Snapshot::copy(Field field,void *context,Sink sink) const
@brief Stream the requested field to the supplied sink.
@param field Field to read. The executable path omits its trailing NUL. Argv and environment
retain their entry delimiters.
@param context Caller-provided context passed unchanged to sink.
@param sink Callback to consume byte spans synchronously.
@return True when all requested bytes were delivered, including an empty snapshot.
```

## Process and thread lifecycle

### `modules/lifecycle/descriptor.cppm`

<a id="process-processstate-53f39fecb"></a>
#### `ProcessState`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L20)

```doxygen
@brief Lifecycle states shared by the process manager, wait channels and execution code.
```

<a id="process-process-ee75e56a1"></a>
#### `Process`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L32)

```doxygen
@brief Schedulable descriptor containing task identity, its lock, and lifecycle state. The manager resolves records and resources.
@details ProcessStore owns its lifetime and the process lock protects scheduling state. Address
spaces, credentials and file contexts can be shared by a thread group. Borrowed pointers and
references require the descriptor or its resources to remain live.
```

<a id="process-id-0050d7f68"></a>
#### `xv::process::Process::id`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L41)

```doxygen
@fn int xv::process::Process::id() const
@brief Return the user process ID shared by the thread group. A kernel task has no user PID.
```

<a id="process-group-leader-6d8868cc0"></a>
#### `xv::process::Process::group_leader`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L42)

```doxygen
@fn Process & xv::process::Process::group_leader()
@brief Borrow the thread-group leader. A task without a group leader refers to itself.
```

<a id="process-threaded-group-b360de572"></a>
#### `xv::process::Process::threaded_group`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L43)

```doxygen
@fn bool xv::process::Process::threaded_group() const
@brief Return whether this thread group has published threaded execution.
```

<a id="process-group-exit-requested-1e983a9d0"></a>
#### `xv::process::Process::group_exit_requested`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L44)

```doxygen
@fn bool xv::process::Process::group_exit_requested() const
@brief Return whether a group-wide exit request has been published.
```

<a id="process-exec-stopped-85153a671"></a>
#### `xv::process::Process::exec_stopped`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L45)

```doxygen
@fn bool xv::process::Process::exec_stopped() const
@brief Return whether a sibling owns the exec transition and is draining this thread.
```

<a id="process-prepare-exec-1498ecff0"></a>
#### `xv::process::Process::prepare_exec`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L47)

```doxygen
@fn bool xv::process::Process::prepare_exec()
@brief Acquire the current group's exec transition and drain siblings. Returns false if
another exec or group exit wins. A successful caller must pair this with finish_exec().
```

<a id="process-finish-exec-2c23847bc"></a>
#### `xv::process::Process::finish_exec`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L48)

```doxygen
@fn void xv::process::Process::finish_exec()
@brief Release the exec transition after publishing the image or abandoning the load.
```

<a id="process-request-group-exit-a311ad8f9"></a>
#### `xv::process::Process::request_group_exit`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L49)

```doxygen
@fn void xv::process::Process::request_group_exit(int status, int signal)
@brief Publish the first exit status and signal for a threaded group. Subsequent requests
preserve the first result.
```

<a id="process-thread-id-42aa7519d"></a>
#### `xv::process::Process::thread_id`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L52)

```doxygen
@fn int xv::process::Process::thread_id() const
@brief Return the descriptor's scheduler-facing task identifier. Live user threads have
positive TIDs and kernel tasks use negative IDs.
```

<a id="process-debug-name-7182d2a33"></a>
#### `xv::process::Process::debug_name`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L56)

```doxygen
@fn const char *xv::process::Process::debug_name() const
@brief Borrow the descriptor's bounded task name. Copy it before releasing the descriptor
lifetime.
```

<a id="process-mark-filesystem-worker-709696944"></a>
#### `xv::process::Process::mark_filesystem_worker`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L63)

```doxygen
@fn void xv::process::Process::mark_filesystem_worker()
@brief Mark the executing descriptor as a filesystem worker for filesystem routing.
```

<a id="process-filesystem-worker-d3da524dd"></a>
#### `xv::process::Process::filesystem_worker`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L64)

```doxygen
@fn bool xv::process::Process::filesystem_worker() const
@brief Return the filesystem-worker designation of this descriptor.
```

<a id="process-is-killed-3b8915ed5"></a>
#### `xv::process::Process::is_killed`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L65)

```doxygen
@fn bool xv::process::Process::is_killed() const
@brief Check whether the task should stop its current operation.
@details Also reports exec or group exit and interrupting signals. A caught
signal marks the current syscall as interrupted.
```

<a id="process-request-kill-ac77dc804"></a>
#### `xv::process::Process::request_kill`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L66)

```doxygen
@fn void xv::process::Process::request_kill()
@brief Mark this descriptor for legacy kill or fault termination.
```

<a id="process-termination-status-6857f8985"></a>
#### `xv::process::Process::termination_status`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L67)

```doxygen
@fn int xv::process::Process::termination_status(int *signal = nullptr) const
@brief Return the plain termination result. Optionally store the terminating signal through
the kernel output pointer.
```

<a id="process-signal-action-66bf14a8e"></a>
#### `xv::process::Process::signal_action`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L68)

```doxygen
@fn int xv::process::Process::signal_action(int signal, unsigned long action, unsigned long old, unsigned long restorer)
@brief Read or install a signal action using optional user buffers. The restorer is the user
return trampoline address. Returns zero or -1.
```

<a id="process-signal-mask-4b9e299c4"></a>
#### `xv::process::Process::signal_mask`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L70)

```doxygen
@fn int xv::process::Process::signal_mask(int how, unsigned long set, unsigned long old)
@brief Apply the requested mask operation and optionally copy the old mask to userspace. User
address zero suppresses its associated transfer.
```

<a id="process-signal-pending-f6a71234b"></a>
#### `xv::process::Process::signal_pending`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L71)

```doxygen
@fn int xv::process::Process::signal_pending(unsigned long set)
@brief Copy the blocked pending signal mask to the supplied user address.
```

<a id="process-signal-suspend-d4a26e279"></a>
#### `xv::process::Process::signal_suspend`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L72)

```doxygen
@fn int xv::process::Process::signal_suspend(unsigned long set)
@brief Temporarily install the user-supplied mask and wait for signal delivery. Returns -EINTR
when a caught signal interrupted the wait, or -1 otherwise.
```

<a id="process-signal-return-3b36e25ee"></a>
#### `xv::process::Process::signal_return`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L73)

```doxygen
@fn unsigned long xv::process::Process::signal_return()
@brief Restore the saved user signal frame after validation. Returns the saved result register
value or an error value on an invalid frame.
```

<a id="process-begin-system-call-52e12fc51"></a>
#### `xv::process::Process::begin_system_call`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L74)

```doxygen
@fn void xv::process::Process::begin_system_call()
@brief Clear the per-syscall interruption flag before dispatch.
```

<a id="process-finish-system-call-b6f9c4901"></a>
#### `xv::process::Process::finish_system_call`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L75)

```doxygen
@fn long xv::process::Process::finish_system_call(unsigned flags, unsigned long argument, long result)
@brief Release file pins and resolve interruption or restart for the completed syscall.
@param flags Driver-supplied syscall policy, including restart eligibility.
@param argument Original first syscall argument restored when replaying the call.
@param result Result returned by the syscall handler.
@return The result to place in the user return register.
```

<a id="process-stop-requested-f4c8619fc"></a>
#### `xv::process::Process::stop_requested`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L77)

```doxygen
@fn inline bool xv::process::Process::stop_requested() const
@brief Return whether the task has an applicable job-control stop pending. Checking may claim
a pending group-directed signal.
```

<a id="process-pin-cpu-eed94daaf"></a>
#### `xv::process::Process::pin_cpu`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L79)

```doxygen
@fn int xv::process::Process::pin_cpu(int index)
@brief Apply affinity to a valid hart index. Returns zero on success or -1 for an out-of-range
index.
```

<a id="process-scheduling-task-e6a4d8fb4"></a>
#### `xv::process::Process::scheduling_task`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L80)

```doxygen
@fn xv::scheduling::Task *xv::process::Process::scheduling_task() const
@brief Borrow the registered scheduler task while the descriptor is live.
```

<a id="process-kernel-stack-516cc1258"></a>
#### `xv::process::Process::kernel_stack`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L81)

```doxygen
@fn unsigned long xv::process::Process::kernel_stack() const
@brief Return the base virtual address of this descriptor's kernel stack.
```

<a id="process-trap-frame-address-0d9d0f525"></a>
#### `xv::process::Process::trap_frame_address`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L82)

```doxygen
@fn unsigned long xv::process::Process::trap_frame_address() const
@brief Return the user virtual address of the trap frame slot assigned to this thread.
```

<a id="process-registers-210b8425c"></a>
#### `xv::process::Process::registers`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L83)

```doxygen
@fn TrapFrame *xv::process::Process::registers()
@brief Borrow the saved register frame. Kernel-only tasks may have no user frame.
```

<a id="process-create-image-5d42c2a7a"></a>
#### `xv::process::Process::create_image`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L85)

```doxygen
@fn bool xv::process::Process::create_image(AddressSpace &image, bool describe = true)
@brief Initialize a candidate address space and any requested layout metadata. Returns false
if memory setup fails.
```

<a id="process-commit-image-f32eb0aea"></a>
#### `xv::process::Process::commit_image`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L86)

```doxygen
@fn void xv::process::Process::commit_image(AddressSpace &image, unsigned long entry, unsigned long stack, unsigned long arguments, const char *path, unsigned long environment = 0, ExecSnapshot *snapshot = nullptr)
@brief Install a prepared image, set the initial user registers and publish exec metadata.
Call with the thread group reserved for exec and sibling execution drained.
@param image Prepared address space whose contents are committed to this task.
@param entry Initial user program counter.
@param stack Initial user stack pointer.
@param arguments User address of the argument vector.
@param path Kernel string naming the executable.
@param environment User address of the environment vector, or zero.
@param snapshot Optional prepared executable metadata.
```

<a id="process-task_token-d76961b75"></a>
#### `xv::process::Process::task_token`

[Source](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L40)

```doxygen
@fn ProcessToken xv::process::Process::task_token() const
@brief Return the durable identity of this live descriptor. Copy it before releasing the lifetime pin.
```

## Manager interfaces

### `modules/manager/families/family_record.cppm`

<a id="process-familyrecord-985be6458"></a>
#### `FamilyRecord`

[Source](../../../kernel/services/process/modules/manager/families/family_record.cppm#L8)

```doxygen
@brief Storage-owned topology and wait state for one descriptor. ProcessFamiliesManager controls
its links and reservations.
```

<a id="process-detached-53a6b7f5e"></a>
#### `xv::process::FamilyRecord::detached`

[Source](../../../kernel/services/process/modules/manager/families/family_record.cppm#L11)

```doxygen
@fn bool xv::process::FamilyRecord::detached() const
@brief Check that topology, pending queues and waiter reservations have been cleared before
retirement.
```

### `modules/manager/families/process_families_manager.cppm`

<a id="process-processfamiliesmanager-d2c4f2958"></a>
#### `ProcessFamiliesManager`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L12)

```doxygen
@brief Own the parent-child topology, queued child events and deferred SIGCHLD notifications.
@details ProcessManager's family lock protects topology and event queues. A caller modifying
reported state also holds the child lock. Queue producers can use the separate notification lock
while holding only the child lock.
```

<a id="process-processfamiliesmanager-6d1da8f8c"></a>
#### `xv::process::ProcessFamiliesManager::ProcessFamiliesManager`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L15)

```doxygen
@fn constexpr explicit xv::process::ProcessFamiliesManager::ProcessFamiliesManager(ProcessStore &store)
@brief Use the family records associated with descriptors from the supplied store.
```

<a id="process-initialize-2c65b34fd"></a>
#### `xv::process::ProcessFamiliesManager::initialize`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L17)

```doxygen
@fn void xv::process::ProcessFamiliesManager::initialize()
@brief Initialize the separate notification queue lock before publication.
```

<a id="process-attach-533a3d7a8"></a>
#### `xv::process::ProcessFamiliesManager::attach`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L18)

```doxygen
@fn void xv::process::ProcessFamiliesManager::attach(Process &parent, Process &child)
@brief Append a detached child to the parent under the family lock. Establishes the parent
reference.
```

<a id="process-detach-870887386"></a>
#### `xv::process::ProcessFamiliesManager::detach`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L19)

```doxygen
@fn void xv::process::ProcessFamiliesManager::detach(Process &child)
@brief Unlink a child and remove it from the parent's event queues under the family lock.
```

<a id="process-queue-notification-4782972ea"></a>
#### `xv::process::ProcessFamiliesManager::queue_notification`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L20)

```doxygen
@fn void xv::process::ProcessFamiliesManager::queue_notification(Process &child)
@brief Queue one deferred notification for the child. Repeated requests coalesce until it is
removed.
```

<a id="process-pop-notification-009dcfb81"></a>
#### `xv::process::ProcessFamiliesManager::pop_notification`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L21)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::pop_notification()
@brief Remove and return the next pending notification, or nullptr. The caller holds the
family lock to keep the returned descriptor live.
```

<a id="process-parent-9e94d4cf4"></a>
#### `xv::process::ProcessFamiliesManager::parent`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L23)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::parent(Process &child)
@brief Borrow the child's parent while holding the family lock. Returns nullptr for a detached
child.
```

<a id="process-first-child-b837cd8c4"></a>
#### `xv::process::ProcessFamiliesManager::first_child`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L24)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::first_child(Process &parent)
@brief Borrow the first child under the family lock, or return nullptr for an empty list.
```

<a id="process-next-sibling-80ac6f512"></a>
#### `xv::process::ProcessFamiliesManager::next_sibling`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L25)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::next_sibling(Process &child)
@brief Borrow the next sibling under the family lock, or return nullptr at the end.
```

<a id="process-first-event-035e89f51"></a>
#### `xv::process::ProcessFamiliesManager::first_event`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L26)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::first_event(Process &parent, unsigned kind)
@brief Borrow the first child on the event queue. Queue kinds 0, 1 and 2 correspond to exit,
stop and continue.
```

<a id="process-next-event-1dc7cbb09"></a>
#### `xv::process::ProcessFamiliesManager::next_event`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L27)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::next_event(Process &child, unsigned kind)
@brief Advance the selected event queue while the family lock is held.
```

<a id="process-has-event-5a6054968"></a>
#### `xv::process::ProcessFamiliesManager::has_event`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L28)

```doxygen
@fn bool xv::process::ProcessFamiliesManager::has_event(Process &child, unsigned kind)
@brief Check whether the child is linked on the selected event queue under the family lock.
```

<a id="process-wait-channel-a2340d4f3"></a>
#### `xv::process::ProcessFamiliesManager::wait_channel`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L29)

```doxygen
@fn void *xv::process::ProcessFamiliesManager::wait_channel(Process &parent)
@brief Return the stable channel key for the parent's child events. Its lifetime is tied to
the parent's storage record.
```

<a id="process-refresh-events-129b8f6e8"></a>
#### `xv::process::ProcessFamiliesManager::refresh_events`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L30)

```doxygen
@fn void xv::process::ProcessFamiliesManager::refresh_events(Process &child, bool exited, bool stop_pending)
@brief Reconcile the exit, stop and continue queues with the child state. Requires the family
lock and child lock.
```

<a id="process-report-stop-d28b53189"></a>
#### `xv::process::ProcessFamiliesManager::report_stop`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L31)

```doxygen
@fn void xv::process::ProcessFamiliesManager::report_stop(Process &child)
@brief Record a stop and mark the child for deferred notification. The caller holds the child
lock and separately queues delivery.
```

<a id="process-report-continue-c6f3295d8"></a>
#### `xv::process::ProcessFamiliesManager::report_continue`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L32)

```doxygen
@fn void xv::process::ProcessFamiliesManager::report_continue(Process &child)
@brief Record a continue and mark the child for deferred notification. The caller holds the
child lock and separately queues delivery.
```

<a id="process-take-notification-232180533"></a>
#### `xv::process::ProcessFamiliesManager::take_notification`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L33)

```doxygen
@fn bool xv::process::ProcessFamiliesManager::take_notification(Process &child)
@brief Clear and return the child's deferred-signal flag while holding its lock. The wait
event remains available.
```

<a id="process-wait-claimed-8d30eae38"></a>
#### `xv::process::ProcessFamiliesManager::wait_claimed`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L34)

```doxygen
@fn bool xv::process::ProcessFamiliesManager::wait_claimed(Process &child)
@brief Return whether a waiter has reserved the child event while copying status to userspace.
```

<a id="process-claim-wait-5f23c968c"></a>
#### `xv::process::ProcessFamiliesManager::claim_wait`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L35)

```doxygen
@fn void xv::process::ProcessFamiliesManager::claim_wait(Process &child, int tid)
@brief Reserve the child event to a waiter TID under the family and child locks.
```

<a id="process-release-wait-d899338c0"></a>
#### `xv::process::ProcessFamiliesManager::release_wait`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L36)

```doxygen
@fn void xv::process::ProcessFamiliesManager::release_wait(Process &child)
@brief Clear the reservation after status copy completes or fails. Hold the family and child
locks.
```

<a id="process-consume-wait-event-3b3170dbc"></a>
#### `xv::process::ProcessFamiliesManager::consume_wait_event`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L37)

```doxygen
@fn void xv::process::ProcessFamiliesManager::consume_wait_event(Process &child, bool stopped)
@brief Mark the reported stop or continue as consumed after a successful status copy. Refresh
event queues separately before dropping the locks.
```

<a id="process-clear-wait-record-84bf5e972"></a>
#### `xv::process::ProcessFamiliesManager::clear_wait_record`

[Source](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L38)

```doxygen
@fn void xv::process::ProcessFamiliesManager::clear_wait_record(Process &child)
@brief Cancel any deferred notification and reset the child wait state before descriptor
reuse.
```

### `modules/manager/groups/platform.cppm`

<a id="process-allocate-group-object-7c2da4b75"></a>
#### `xv::process::detail::allocate_group_object`

[Source](../../../kernel/services/process/modules/manager/groups/platform.cppm#L6)

```doxygen
@fn void *xv::process::detail::allocate_group_object(unsigned long bytes, unsigned long alignment)
@brief Allocate storage with the supplied size and alignment, or return nullptr. This operation
must not sleep under the group lock.
```

<a id="process-free-group-object-060449b37"></a>
#### `xv::process::detail::free_group_object`

[Source](../../../kernel/services/process/modules/manager/groups/platform.cppm#L7)

```doxygen
@fn void xv::process::detail::free_group_object(void *page)
@brief Return previously allocated group or session storage without sleeping.
```

<a id="process-group-fail-7915a35b0"></a>
#### `xv::process::detail::group_fail`

[Source](../../../kernel/services/process/modules/manager/groups/platform.cppm#L8)

```doxygen
@fn void xv::process::detail::group_fail(const char *message)
@brief Report an unrecoverable group invariant failure and stop the kernel.
```

### `modules/manager/groups/process_groups.cppm`

<a id="process-session-0de43f7c3"></a>
#### `Session`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L12)

```doxygen
@brief Session state protected by the process-group lock, including controlling terminal and
foreground group.
```

<a id="process-processgroup-af9c823e6"></a>
#### `ProcessGroup`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L20)

```doxygen
@brief Group owned and indexed by ProcessGroups. The member list is protected by the group lock.
```

<a id="process-groupvisitor-159a59f82"></a>
#### `GroupVisitor`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L28)

```doxygen
@brief Callback for synchronous iteration while the group lock holds members alive.
```

<a id="process-visit-d8fddc7ba"></a>
#### `xv::process::GroupVisitor::visit`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L32)

```doxygen
@fn virtual void xv::process::GroupVisitor::visit(ProcessMembership &member) = 0
@brief Visit a borrowed member. Do not sleep, take a process lock, reenter the group registry
or retain the member.
```

<a id="process-processgroups-ded59b1a6"></a>
#### `ProcessGroups`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L40)

```doxygen
@brief Own sessions, group membership and terminal associations under one registry lock.
```

<a id="process-initialize-3ab5f632e"></a>
#### `xv::process::ProcessGroups::initialize`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L45)

```doxygen
@fn void xv::process::ProcessGroups::initialize()
@brief Initialize the group registry before creating the first session.
```

<a id="process-pin-terminal-6d5a17358"></a>
#### `xv::process::ProcessGroups::pin_terminal`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L47)

```doxygen
@fn void *xv::process::ProcessGroups::pin_terminal(const ProcessMembership &caller,void *(*pin)(void *))
@brief Invoke the pin callback on the caller's controlling terminal and return the retained
handle or nullptr. The callback runs under the group lock and may only acquire an atomic
lifetime pin.
```

<a id="process-claim-terminal-95a9338f6"></a>
#### `xv::process::ProcessGroups::claim_terminal`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L48)

```doxygen
@fn int xv::process::ProcessGroups::claim_terminal(const ProcessMembership &caller, void *terminal)
@brief Attach the terminal to an eligible session. Returns zero on success or -1 when the
claim is invalid.
```

<a id="process-foreground-1672ceaa6"></a>
#### `xv::process::ProcessGroups::foreground`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L49)

```doxygen
@fn int xv::process::ProcessGroups::foreground(const ProcessMembership &caller, void *terminal)
@brief Return the foreground group for the caller's controlling terminal or -1 when the
terminal does not match.
```

<a id="process-set-foreground-cda09b19a"></a>
#### `xv::process::ProcessGroups::set_foreground`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L50)

```doxygen
@fn int xv::process::ProcessGroups::set_foreground(const ProcessMembership &caller, void *terminal, int group)
@brief Set the foreground group for the controlling terminal. The target group must belong to
the same session.
```

<a id="process-may-read-terminal-184996a67"></a>
#### `xv::process::ProcessGroups::may_read_terminal`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L51)

```doxygen
@fn bool xv::process::ProcessGroups::may_read_terminal(const ProcessMembership &caller, void *terminal)
@brief Return whether the caller may read the terminal under foreground job-control rules.
```

<a id="process-exit-terminal-db6d057a4"></a>
#### `xv::process::ProcessGroups::exit_terminal`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L52)

```doxygen
@fn void xv::process::ProcessGroups::exit_terminal(const ProcessMembership &caller)
@brief Clear the controlling terminal when the owning session leader exits.
```

<a id="process-detach-terminal-b80fbded8"></a>
#### `xv::process::ProcessGroups::detach_terminal`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L53)

```doxygen
@fn void xv::process::ProcessGroups::detach_terminal(void *terminal)
@brief Remove references to the terminal throughout the registry.
```

<a id="process-visit-foreground-78b9b1527"></a>
#### `xv::process::ProcessGroups::visit_foreground`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L54)

```doxygen
@fn void xv::process::ProcessGroups::visit_foreground(void *terminal, GroupVisitor &visitor)
@brief Visit members of the terminal's foreground group, if any. Uses the same locked callback
contract as visit_group().
```

<a id="process-create-initial-965ecea34"></a>
#### `xv::process::ProcessGroups::create_initial`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L55)

```doxygen
@fn bool xv::process::ProcessGroups::create_initial(ProcessMembership &member, int pid)
@brief Create the initial session and group for the supplied PID and attach its detached
membership record.
```

<a id="process-inherit-ddd36fe71"></a>
#### `xv::process::ProcessGroups::inherit`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L56)

```doxygen
@fn void xv::process::ProcessGroups::inherit(ProcessMembership &child, int pid, const ProcessMembership &parent)
@brief Attach a new child to the parent's group under the group lock. The child must be
detached and the parent must be registered.
```

<a id="process-reparent-1da33f2e1"></a>
#### `xv::process::ProcessGroups::reparent`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L57)

```doxygen
@fn void xv::process::ProcessGroups::reparent(ProcessMembership &child, int parent)
@brief Update the parent PID used for group-change authorization.
```

<a id="process-did-exec-e0d535ed1"></a>
#### `xv::process::ProcessGroups::did_exec`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L58)

```doxygen
@fn void xv::process::ProcessGroups::did_exec(ProcessMembership &member)
@brief Mark the member as having executed a new image for the parent-initiated group-change
rule.
```

<a id="process-release-7a69900a6"></a>
#### `xv::process::ProcessGroups::release`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L59)

```doxygen
@fn void xv::process::ProcessGroups::release(ProcessMembership &member)
@brief Detach the member and clear its process identity before descriptor retirement.
```

<a id="process-get-group-cd28f143a"></a>
#### `xv::process::ProcessGroups::get_group`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L60)

```doxygen
@fn int xv::process::ProcessGroups::get_group(const ProcessMembership &caller)
@brief Return the caller's group ID or -1 when unregistered.
```

<a id="process-get-session-992d3c309"></a>
#### `xv::process::ProcessGroups::get_session`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L61)

```doxygen
@fn int xv::process::ProcessGroups::get_session(const ProcessMembership &caller, int pid)
@brief Return the target's session ID or -1. Zero PID selects the caller.
```

<a id="process-set-group-4b473723d"></a>
#### `xv::process::ProcessGroups::set_group`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L62)

```doxygen
@fn int xv::process::ProcessGroups::set_group(ProcessMembership &caller, int pid, int group)
@brief Change group membership under parent, exec and session rules. Zero PID selects the
caller and zero group uses the target PID.
```

<a id="process-create-session-e90183379"></a>
#### `xv::process::ProcessGroups::create_session`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L63)

```doxygen
@fn int xv::process::ProcessGroups::create_session(ProcessMembership &caller)
@brief Create a session and group for a caller eligible to become their leader. Returns the
new session ID or -1.
```

<a id="process-visit-group-eaddcb257"></a>
#### `xv::process::ProcessGroups::visit_group`

[Source](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L65)

```doxygen
@fn void xv::process::ProcessGroups::visit_group(const ProcessMembership &caller, int group, GroupVisitor &visitor)
@brief Visit a selected group while holding the registry lock. Zero selects the caller's
group. The visitor must not sleep, take process locks or reenter the registry.
```

### `modules/manager/groups/process_membership.cppm`

<a id="process-processmembership-07b51742c"></a>
#### `ProcessMembership`

[Source](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L10)

```doxygen
@brief Process-group membership stored outside the descriptor and bound to its owner before publication.
```

<a id="process-processmembership-642eb3491"></a>
#### `xv::process::ProcessMembership::ProcessMembership`

[Source](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L14)

```doxygen
@fn constexpr explicit xv::process::ProcessMembership::ProcessMembership(Process *owner = nullptr)
@brief Create a detached membership record for the associated task. Tests may omit the owner.
```

<a id="process-owner-c63966852"></a>
#### `xv::process::ProcessMembership::owner`

[Source](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L19)

```doxygen
@fn inline Process *xv::process::ProcessMembership::owner() const
@brief Borrow the process during a ProcessGroups visitor call. The pointer must not outlive
that callback.
```

<a id="process-registered-8476841d5"></a>
#### `xv::process::ProcessMembership::registered`

[Source](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L29)

```doxygen
@fn inline bool xv::process::ProcessMembership::registered() const
@brief Check for a lingering group association during retirement. The caller must have
completed group removal first.
```

<a id="process-bind-21c3b3930"></a>
#### `xv::process::MembershipManager::bind`

[Source](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L49)

```doxygen
@fn static void xv::process::MembershipManager::bind(TaskRecordBindings &bindings, ProcessMembership &membership, Process &process)
@brief Bind a detached group membership record to a new descriptor before publication.
```

### `modules/manager/internal/api.cppm`

<a id="process-xv-process-route-4e40b53fe"></a>
#### `XV_PROCESS_ROUTE`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L27)

```doxygen
@brief Define the typed, synchronous requests offered to other process submodules.
@details The route list is also included by assembly, which binds one handler per request at
boot. Call send() only after binding has completed.
```

<a id="process-prepare-wait-29a7c909e"></a>
#### `xv::process::internal::prepare_wait`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L89)

```doxygen
@fn void xv::process::internal::prepare_wait(void *channel, bool interruptible)
@brief Register the current task on a channel while the condition lock is held. Set
interruptible to allow pending signals to end the wait.
```

<a id="process-sleep-current-95a232855"></a>
#### `xv::process::internal::sleep_current`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L90)

```doxygen
@fn void xv::process::internal::sleep_current()
@brief After releasing the condition lock, sleep if the registered channel is still pending.
```

<a id="process-wire-poll-routes-91c06e436"></a>
#### `xv::process::internal::wire_poll_routes`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L91)

```doxygen
@fn void xv::process::internal::wire_poll_routes()
@brief Bind the kernel-facing poll operations to the process wait registry during service
assembly.
```

<a id="process-wake-one-d3b86576e"></a>
#### `xv::process::internal::wake_one`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L93)

```doxygen
@var xv::process::internal::wake_one
@brief Wake at most one ordinary waiter and notify polling subscriptions on the channel.
```

<a id="process-create-poll-wait-fd05ec17f"></a>
#### `xv::process::internal::create_poll_wait`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L94)

```doxygen
@var xv::process::internal::create_poll_wait
@brief Create a scoped poll wait tied to the current execution context.
```

<a id="process-expire-timers-81df2114c"></a>
#### `xv::process::internal::expire_timers`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L95)

```doxygen
@var xv::process::internal::expire_timers
@brief Expire poll deadlines at the supplied absolute monotonic time in milliseconds.
```

<a id="process-next-timer-e3ab83522"></a>
#### `xv::process::internal::next_timer`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L96)

```doxygen
@var xv::process::internal::next_timer
@brief Query the next absolute deadline in milliseconds. The result is ~0UL if none is armed.
```

### `modules/manager/internal/routes.inc`

<a id="process-create-initial-process-935c5e4d4"></a>
#### `xv::process::internal::create_initial_process`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L1)

```doxygen
@var xv::process::internal::create_initial_process
@brief Allocate the initial process and publish it to the scheduler. Called once after
initialize().
```

<a id="process-reclaim-inactive-mappings-6e51bc429"></a>
#### `xv::process::internal::reclaim_inactive_mappings`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L2)

```doxygen
@var xv::process::internal::reclaim_inactive_mappings
@brief Ask memory to reclaim inactive mappings from registered process address spaces. Returns
the accumulated number of pages reclaimed.
```

<a id="process-fork-process-065b10cf8"></a>
#### `xv::process::internal::fork_process`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L3)

```doxygen
@var xv::process::internal::fork_process
@brief Clone the caller's address space, file context and process state. Returns the child's PID
to the parent or a negative value on failure. The child resumes with zero.
```

<a id="process-create-thread-d9d89a8ff"></a>
#### `xv::process::internal::create_thread`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L4)

```doxygen
@var xv::process::internal::create_thread
@brief Start an execution context in the caller's thread group. Returns a positive TID or a
negative errno value.
```

<a id="process-join-thread-71f8fd873"></a>
#### `xv::process::internal::join_thread`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L5)

```doxygen
@var xv::process::internal::join_thread
@brief Join a sibling and optionally write its result to a caller user address. Returns zero or
a negative errno value. A failed copy leaves the target joinable.
```

<a id="process-wait-word-ea88c37e9"></a>
#### `xv::process::internal::wait_word`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L6)

```doxygen
@var xv::process::internal::wait_word
@brief Wait in the caller's thread group while an aligned user word equals the expected value.
The deadline is absolute monotonic milliseconds, with zero meaning no timeout.
```

<a id="process-signal-thread-69858135c"></a>
#### `xv::process::internal::signal_thread`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L7)

```doxygen
@var xv::process::internal::signal_thread
@brief Send a signal to the caller or another live thread in its group. Returns zero or a
negative errno value.
```

<a id="process-wake-word-7aa107090"></a>
#### `xv::process::internal::wake_word`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L8)

```doxygen
@var xv::process::internal::wake_word
@brief Wake up to the requested number of waiters on an aligned user word in the caller's thread
group. Returns the number woken or a negative errno value.
```

<a id="process-exit-thread-322dc96a9"></a>
#### `xv::process::internal::exit_thread`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L9)

```doxygen
@var xv::process::internal::exit_thread
@brief Terminate the current thread with a join result. The last live thread completes process
exit.
```

<a id="process-exit-process-acfe00da6"></a>
#### `xv::process::internal::exit_process`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L10)

```doxygen
@var xv::process::internal::exit_process
@brief Terminate the current thread group with the supplied plain status and optional signal.
This operation never returns.
```

<a id="process-wait-4b51160f6"></a>
#### `xv::process::internal::wait`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L11)

```doxygen
@var xv::process::internal::wait
@brief Reap a child and optionally write its plain exit status to a caller user address. Returns
the child PID or -1.
```

<a id="process-waitpid-cfcd1b0df"></a>
#### `xv::process::internal::waitpid`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L12)

```doxygen
@var xv::process::internal::waitpid
@brief Wait for an encoded child event. Accepts PID and process-group selectors plus WNOHANG,
WUNTRACED and WCONTINUED.
```

<a id="process-kill-92e9a5e16"></a>
#### `xv::process::internal::kill`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L13)

```doxygen
@var xv::process::internal::kill
@brief Request termination of the identified user process using the legacy kill operation.
Returns zero on success or -1 if no target can be killed.
```

<a id="process-send-signal-f31344381"></a>
#### `xv::process::internal::send_signal`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L14)

```doxygen
@var xv::process::internal::send_signal
@brief Send a standard signal to the selected process or group. Signal zero checks existence and
permission without delivering a signal.
```

<a id="process-deliver-signals-5b4378940"></a>
#### `xv::process::internal::deliver_signals`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L15)

```doxygen
@var xv::process::internal::deliver_signals
@brief Process pending stop, continue, termination and handler delivery for the current task
before it returns to user mode.
```

<a id="process-set-signal-disposition-128a7ca62"></a>
#### `xv::process::internal::set_signal_disposition`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L16)

```doxygen
@var xv::process::internal::set_signal_disposition
@brief Set the legacy default or ignore action on the current process. Returns the previous
disposition or -1.
```

<a id="process-post-terminal-interrupt-942b33015"></a>
#### `xv::process::internal::post_terminal_interrupt`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L17)

```doxygen
@var xv::process::internal::post_terminal_interrupt
@brief Post a signal to the terminal's foreground group for deferred delivery processing.
```

<a id="process-service-signal-notifications-8c766fa97"></a>
#### `xv::process::internal::service_signal_notifications`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L18)

```doxygen
@var xv::process::internal::service_signal_notifications
@brief Drain deferred signal and child notifications at a point where the process locks can be
taken.
```

<a id="process-detach-terminal-2159dde15"></a>
#### `xv::process::internal::detach_terminal`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L19)

```doxygen
@var xv::process::internal::detach_terminal
@brief Drop session associations for the supplied terminal identity.
```

<a id="process-pin-controlling-terminal-251da4119"></a>
#### `xv::process::internal::pin_controlling_terminal`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L20)

```doxygen
@var xv::process::internal::pin_controlling_terminal
@brief Acquire a lifetime pin on the caller's controlling terminal. Returns nullptr without a
terminal or when it cannot be pinned. Release a successful pin through the device service.
```

<a id="process-claim-terminal-0a528c025"></a>
#### `xv::process::internal::claim_terminal`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L21)

```doxygen
@var xv::process::internal::claim_terminal
@brief Assign a terminal to the calling session if permitted. Returns zero on success or a
negative error.
```

<a id="process-terminal-foreground-fa500ab4a"></a>
#### `xv::process::internal::terminal_foreground`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L22)

```doxygen
@var xv::process::internal::terminal_foreground
@brief Return the foreground process group for the caller's controlling terminal, or a negative
error.
```

<a id="process-set-terminal-foreground-7404cdce3"></a>
#### `xv::process::internal::set_terminal_foreground`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L23)

```doxygen
@var xv::process::internal::set_terminal_foreground
@brief Assign a process group in the caller's session to the controlling terminal. Returns zero
or a negative error.
```

<a id="process-may-read-terminal-015c21b34"></a>
#### `xv::process::internal::may_read_terminal`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L24)

```doxygen
@var xv::process::internal::may_read_terminal
@brief Check whether the calling task can read the supplied terminal under the job-control
rules.
```

<a id="process-get-process-group-2380cf40b"></a>
#### `xv::process::internal::get_process_group`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L25)

```doxygen
@var xv::process::internal::get_process_group
@brief Return the process group of the current process.
```

<a id="process-set-process-group-d1ae9d254"></a>
#### `xv::process::internal::set_process_group`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L26)

```doxygen
@var xv::process::internal::set_process_group
@brief Move the selected process into a process group subject to session and parent rules. Zero
PID selects self and zero group selects the target PID.
```

<a id="process-get-session-4d18decd5"></a>
#### `xv::process::internal::get_session`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L27)

```doxygen
@var xv::process::internal::get_session
@brief Return the session identifier for the selected process. Zero PID selects self.
```

<a id="process-create-session-46f6c01ec"></a>
#### `xv::process::internal::create_session`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L28)

```doxygen
@var xv::process::internal::create_session
@brief Make the caller a session and process-group leader. Returns the session identifier or -1.
```

<a id="process-wakeup-ff4cdd2e1"></a>
#### `xv::process::internal::wakeup`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L29)

```doxygen
@var xv::process::internal::wakeup
@brief Wake tasks waiting on the channel and notify its polling subscriptions.
```

<a id="process-create-kernel-task-db246cec9"></a>
#### `xv::process::internal::create_kernel_task`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L30)

```doxygen
@var xv::process::internal::create_kernel_task
@brief Publish a permanent boot-time kernel task. It uses a kernel stack and never enters user
mode or accepts user signals.
```

<a id="process-dump-794bb82be"></a>
#### `xv::process::internal::dump`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L31)

```doxygen
@var xv::process::internal::dump
@brief Print diagnostic information about registered process descriptors.
```

<a id="process-snapshot-thread-after-6845c0469"></a>
#### `xv::process::internal::snapshot_thread_after`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L32)

```doxygen
@var xv::process::internal::snapshot_thread_after
@brief Copy the next thread snapshot after the TID cursor, filtered by PID when requested.
Returns false at the end of the scan.
```

<a id="process-snapshot-after-6297d336c"></a>
#### `xv::process::internal::snapshot_after`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L33)

```doxygen
@var xv::process::internal::snapshot_after
@brief Copy the next process snapshot with PID greater than the cursor. Returns false at the end
of the scan.
```

<a id="process-inspect-exec-0a4c87895"></a>
#### `xv::process::internal::inspect_exec`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L34)

```doxygen
@var xv::process::internal::inspect_exec
@brief Copy a selected executable snapshot field for the target PID, subject to inspector
permissions. Returns whether the snapshot was copied.
```

<a id="process-inspect-files-9263e8918"></a>
#### `xv::process::internal::inspect_files`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L35)

```doxygen
@var xv::process::internal::inspect_files
@brief Visit open-file summaries for the target PID, subject to inspector permissions.
Returns the descriptor count or a negative error. A null visitor only counts entries.
```

<a id="process-prepare-exec-dc5975c08"></a>
#### `xv::process::internal::prepare_exec`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L36)

```doxygen
@var xv::process::internal::prepare_exec
@brief Reserve exec for the current thread and drain its siblings. Returns true on success and
requires a matching finish_exec().
```

<a id="process-finish-exec-dae2567c7"></a>
#### `xv::process::internal::finish_exec`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L37)

```doxygen
@var xv::process::internal::finish_exec
@brief Release the current thread's exec reservation and publish leader-visible metadata when a
worker performed exec.
```

<a id="process-did-exec-053157f97"></a>
#### `xv::process::internal::did_exec`

[Source](../../../kernel/services/process/modules/manager/internal/routes.inc#L38)

```doxygen
@var xv::process::internal::did_exec
@brief Record exec for the process group rules, which restrict reassignment by a parent after
exec.
```

### `modules/manager/process_manager.cppm`

<a id="process-processmanager-baac89911"></a>
#### `ProcessManager`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L18)

```doxygen
@brief Coordinate descriptor lifetimes, thread groups, child waits and signal delivery.
@details Assembly owns the concrete manager instance. Other process submodules send requests
through the manager partition, and assembly binds the requests to these methods.
```

<a id="process-processmanager-a439b4c91"></a>
#### `xv::process::ProcessManager::ProcessManager`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L22)

```doxygen
@fn constexpr xv::process::ProcessManager::ProcessManager(ProcessStore &store, SchedulerRequests scheduler, WaitChannels &waits, ProcessGroups &groups)
@brief Construct a coordinator with borrowed services. The store, scheduler receiver, wait
channels and groups must outlive it.
```

<a id="process-initialize-a979f4b6f"></a>
#### `xv::process::ProcessManager::initialize`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L28)

```doxygen
@fn void xv::process::ProcessManager::initialize()
@brief Initialize coordinator-owned PID, family and notification state. Assembly initializes
the referenced services before calling this.
```

<a id="process-create-initial-process-ccd123ba1"></a>
#### `xv::process::ProcessManager::create_initial_process`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L29)

```doxygen
@fn void xv::process::ProcessManager::create_initial_process()
@brief Allocate the initial process and publish it to the scheduler. Called once after
initialize().
```

<a id="process-create-kernel-task-1a38e57b6"></a>
#### `xv::process::ProcessManager::create_kernel_task`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L30)

```doxygen
@fn void xv::process::ProcessManager::create_kernel_task(const char *name, xv::routes::KernelWork work)
@brief Publish a permanent boot-time kernel task. It uses a kernel stack and never enters user
mode or accepts user signals.
@see xv::process::create_kernel_task()
```

<a id="process-kernel-task-return-515405cb0"></a>
#### `xv::process::ProcessManager::kernel_task_return`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L31)

```doxygen
@fn static void xv::process::ProcessManager::kernel_task_return()
@brief Handle an unexpected return from a permanent kernel task.
```

<a id="process-fork-process-704e1f146"></a>
#### `xv::process::ProcessManager::fork_process`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L32)

```doxygen
@fn int xv::process::ProcessManager::fork_process()
@brief Clone the caller's address space, file context and process state. Returns the child's
PID to the parent or a negative value on failure. The child resumes with zero.
@see xv::process::fork_process()
```

<a id="process-create-thread-a9be622e9"></a>
#### `xv::process::ProcessManager::create_thread`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L33)

```doxygen
@fn long xv::process::ProcessManager::create_thread(unsigned long entry, unsigned long argument, unsigned long stack, unsigned long tls)
@brief Start an execution context in the caller's thread group. Returns a positive TID or a
negative errno value.
@see xv::process::create_thread()
```

<a id="process-join-thread-0017f5477"></a>
#### `xv::process::ProcessManager::join_thread`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L35)

```doxygen
@fn int xv::process::ProcessManager::join_thread(int tid, unsigned long result)
@brief Join a sibling and optionally write its result to a caller user address. Returns zero
or a negative errno value. A failed copy leaves the target joinable.
@see xv::process::join_thread()
```

<a id="process-signal-thread-195bb0fc5"></a>
#### `xv::process::ProcessManager::signal_thread`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L36)

```doxygen
@fn int xv::process::ProcessManager::signal_thread(int tid, int signal)
@brief Send a signal to the caller or another live thread in its group. Returns zero or a
negative errno value.
@see xv::process::signal_thread()
```

<a id="process-prepare-exec-fb9357fe8"></a>
#### `xv::process::ProcessManager::prepare_exec`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L37)

```doxygen
@fn bool xv::process::ProcessManager::prepare_exec()
@brief Reserve exec for the current thread and drain its siblings. Returns true on success and
requires a matching finish_exec().
```

<a id="process-finish-exec-20a720e87"></a>
#### `xv::process::ProcessManager::finish_exec`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L38)

```doxygen
@fn void xv::process::ProcessManager::finish_exec()
@brief Release the current thread's exec reservation and publish leader-visible metadata when
a worker performed exec.
```

<a id="process-wait-word-d9848cd56"></a>
#### `xv::process::ProcessManager::wait_word`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L39)

```doxygen
@fn int xv::process::ProcessManager::wait_word(unsigned long address, unsigned expected, unsigned long deadline = 0)
@brief Wait in the caller's thread group while an aligned user word equals the expected value.
The deadline is absolute monotonic milliseconds, with zero meaning no timeout.
@see xv::process::wait_word()
```

<a id="process-wake-word-a4356860f"></a>
#### `xv::process::ProcessManager::wake_word`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L40)

```doxygen
@fn int xv::process::ProcessManager::wake_word(unsigned long address, unsigned count)
@brief Wake up to the requested number of waiters on an aligned user word in the caller's
thread group. Returns the number woken or a negative errno value.
@see xv::process::wake_word()
```

<a id="process-exit-thread-9393bcc89"></a>
#### `xv::process::ProcessManager::exit_thread`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L41)

```doxygen
@fn [[noreturn]] void xv::process::ProcessManager::exit_thread(unsigned long result)
@brief Terminate the current thread with a join result. The last live thread completes process
exit.
@see xv::process::exit_thread()
```

<a id="process-exit-process-05021a047"></a>
#### `xv::process::ProcessManager::exit_process`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L43)

```doxygen
@fn [[noreturn]] void xv::process::ProcessManager::exit_process(int status, int signal = 0)
@brief Terminate the current thread group with the supplied plain status and optional signal.
This operation never returns.
```

<a id="process-wait-73ee36950"></a>
#### `xv::process::ProcessManager::wait`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L44)

```doxygen
@fn int xv::process::ProcessManager::wait(unsigned long status_address)
@brief Reap a child and optionally write its plain exit status to a caller user address.
Returns the child PID or -1.
@see xv::process::wait()
```

<a id="process-waitpid-312be1ad3"></a>
#### `xv::process::ProcessManager::waitpid`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L45)

```doxygen
@fn int xv::process::ProcessManager::waitpid(int pid, unsigned long address, int options)
@brief Wait for an encoded child event. Accepts PID and process-group selectors plus WNOHANG,
WUNTRACED and WCONTINUED.
```

<a id="process-kill-218e49f39"></a>
#### `xv::process::ProcessManager::kill`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L46)

```doxygen
@fn int xv::process::ProcessManager::kill(int pid)
@brief Request termination of the identified user process using the legacy kill operation.
Returns zero on success or -1 if no target can be killed.
@see xv::process::kill()
```

<a id="process-send-signal-c29ed4fb4"></a>
#### `xv::process::ProcessManager::send_signal`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L47)

```doxygen
@fn int xv::process::ProcessManager::send_signal(int target, int signal)
@brief Send a standard signal to the selected process or group. Signal zero checks existence
and permission without delivering a signal.
@see xv::process::send_signal()
```

<a id="process-deliver-signals-5cd2ba7ef"></a>
#### `xv::process::ProcessManager::deliver_signals`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L48)

```doxygen
@fn void xv::process::ProcessManager::deliver_signals()
@brief Process pending stop, continue, termination and handler delivery for the current task
before it returns to user mode.
@see xv::process::deliver_signals()
```

<a id="process-set-signal-disposition-be2ead208"></a>
#### `xv::process::ProcessManager::set_signal_disposition`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L49)

```doxygen
@fn int xv::process::ProcessManager::set_signal_disposition(int signal, int action)
@brief Set the legacy default or ignore action on the current process. Returns the previous
disposition or -1.
@see xv::process::set_signal_disposition()
```

<a id="process-post-terminal-interrupt-dd5f0e327"></a>
#### `xv::process::ProcessManager::post_terminal_interrupt`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L50)

```doxygen
@fn void xv::process::ProcessManager::post_terminal_interrupt(void *terminal, int signal)
@brief Post a signal to the terminal's foreground group for deferred delivery processing.
@see xv::process::post_terminal_interrupt()
```

<a id="process-service-signal-notifications-879a39711"></a>
#### `xv::process::ProcessManager::service_signal_notifications`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L51)

```doxygen
@fn void xv::process::ProcessManager::service_signal_notifications()
@brief Drain deferred signal and child notifications at a point where the process locks can be
taken.
@see xv::process::service_signal_notifications()
```

<a id="process-pin-controlling-terminal-9535f8267"></a>
#### `xv::process::ProcessManager::pin_controlling_terminal`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L52)

```doxygen
@fn void *xv::process::ProcessManager::pin_controlling_terminal()
@brief Acquire a lifetime pin on the caller's controlling terminal. Returns nullptr without a
terminal or when it cannot be pinned. Release a successful pin through the device service.
@see xv::process::pin_controlling_terminal()
```

<a id="process-claim-terminal-51e4e61ed"></a>
#### `xv::process::ProcessManager::claim_terminal`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L53)

```doxygen
@fn int xv::process::ProcessManager::claim_terminal(void *terminal)
@brief Assign a terminal to the calling session if permitted. Returns zero on success or a
negative error.
@see xv::process::claim_terminal()
```

<a id="process-detach-terminal-c0ec69c83"></a>
#### `xv::process::ProcessManager::detach_terminal`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L54)

```doxygen
@fn void xv::process::ProcessManager::detach_terminal(void *terminal)
@brief Drop session associations for the supplied terminal identity.
@see xv::process::detach_terminal()
```

<a id="process-terminal-foreground-20ad3329d"></a>
#### `xv::process::ProcessManager::terminal_foreground`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L55)

```doxygen
@fn int xv::process::ProcessManager::terminal_foreground(void *terminal)
@brief Return the foreground process group for the caller's controlling terminal, or a
negative error.
@see xv::process::terminal_foreground()
```

<a id="process-set-terminal-foreground-97bdd8185"></a>
#### `xv::process::ProcessManager::set_terminal_foreground`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L56)

```doxygen
@fn int xv::process::ProcessManager::set_terminal_foreground(void *terminal, int group)
@brief Assign a process group in the caller's session to the controlling terminal. Returns
zero or a negative error.
@see xv::process::set_terminal_foreground()
```

<a id="process-may-read-terminal-c025e0be6"></a>
#### `xv::process::ProcessManager::may_read_terminal`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L57)

```doxygen
@fn bool xv::process::ProcessManager::may_read_terminal(void *terminal)
@brief Check whether the calling task can read the supplied terminal under the job-control
rules.
@see xv::process::may_read_terminal()
```

<a id="process-wakeup-d79dd0f31"></a>
#### `xv::process::ProcessManager::wakeup`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L58)

```doxygen
@fn void xv::process::ProcessManager::wakeup(void *channel)
@brief Wake tasks waiting on the channel and notify its polling subscriptions.
@see xv::process::wakeup()
```

<a id="process-dump-d06dafabc"></a>
#### `xv::process::ProcessManager::dump`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L59)

```doxygen
@fn void xv::process::ProcessManager::dump()
@brief Print diagnostic information about registered process descriptors.
@see xv::process::dump()
```

<a id="process-snapshot-after-a7d0637b3"></a>
#### `xv::process::ProcessManager::snapshot_after`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L60)

```doxygen
@fn bool xv::process::ProcessManager::snapshot_after(int after, ProcessInfo &result)
@brief Copy the next process snapshot with PID greater than the cursor. Returns false at the
end of the scan.
@see xv::process::snapshot_after()
```

<a id="process-snapshot-thread-after-891e81651"></a>
#### `xv::process::ProcessManager::snapshot_thread_after`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L61)

```doxygen
@fn bool xv::process::ProcessManager::snapshot_thread_after(int after, int pid, ThreadInfo &result)
@brief Copy the next thread snapshot after the TID cursor, filtered by PID when requested.
Returns false at the end of the scan.
@see xv::process::snapshot_thread_after()
```

<a id="process-reclaim-inactive-mappings-389b0ff86"></a>
#### `xv::process::ProcessManager::reclaim_inactive_mappings`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L62)

```doxygen
@fn unsigned xv::process::ProcessManager::reclaim_inactive_mappings()
@brief Ask memory to reclaim inactive mappings from registered process address spaces. Returns
the accumulated number of pages reclaimed.
@see xv::process::reclaim_inactive_mappings()
```

<a id="process-inspect-files-8d647fbfd"></a>
#### `xv::process::ProcessManager::inspect_files`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L63)

```doxygen
@fn int xv::process::ProcessManager::inspect_files(int pid, xv::fs::DescriptorVisitor visitor, void *output, unsigned inspector = ~0U)
@brief Copy up to capacity open-file summaries for the target PID, subject to inspector
permissions. Returns the number copied or a negative error.
@see xv::process::inspect_files()
```

<a id="process-inspect-exec-c930b7eb3"></a>
#### `xv::process::ProcessManager::inspect_exec`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L64)

```doxygen
@fn bool xv::process::ProcessManager::inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector = ~0U)
@brief Copy a selected executable snapshot field for the target PID, subject to inspector
permissions. Returns whether the snapshot was copied.
@see xv::process::inspect_exec()
```

<a id="process-get-process-group-3363ba3ab"></a>
#### `xv::process::ProcessManager::get_process_group`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L65)

```doxygen
@fn int xv::process::ProcessManager::get_process_group()
@brief Return the process group of the current process.
@see xv::process::get_process_group()
```

<a id="process-set-process-group-15fcec6f8"></a>
#### `xv::process::ProcessManager::set_process_group`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L66)

```doxygen
@fn int xv::process::ProcessManager::set_process_group(int pid, int group)
@brief Move the selected process into a process group subject to session and parent rules.
Zero PID selects self and zero group selects the target PID.
@see xv::process::set_process_group()
```

<a id="process-get-session-0a06d401e"></a>
#### `xv::process::ProcessManager::get_session`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L67)

```doxygen
@fn int xv::process::ProcessManager::get_session(int pid)
@brief Return the session identifier for the selected process. Zero PID selects self.
@see xv::process::get_session()
```

<a id="process-create-session-bfa1cda5f"></a>
#### `xv::process::ProcessManager::create_session`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L68)

```doxygen
@fn int xv::process::ProcessManager::create_session()
@brief Make the caller a session and process-group leader. Returns the session identifier or
-1.
@see xv::process::create_session()
```

<a id="process-did-exec-5a8c4f45d"></a>
#### `xv::process::ProcessManager::did_exec`

[Source](../../../kernel/services/process/modules/manager/process_manager.cppm#L69)

```doxygen
@fn void xv::process::ProcessManager::did_exec(Process &process)
@brief Record exec for the process group rules, which restrict reassignment by a parent after
exec.
```

### `modules/manager/records/bindings.cppm`

<a id="process-token-71d90b4b1"></a>
#### `xv::process::TaskRecordManager::token`

[Source](../../../kernel/services/process/modules/manager/records/bindings.cppm#L37)

```doxygen
@fn static Token xv::process::TaskRecordManager::token(const ProcessType &process)
@brief Issue the typed record token for a live descriptor. The token can be copied without extending the task lifetime.
```

<a id="process-borrow-23384df10"></a>
#### `xv::process::TaskRecordManager::borrow`

[Source](../../../kernel/services/process/modules/manager/records/bindings.cppm#L43)

```doxygen
@fn static Record *xv::process::TaskRecordManager::borrow(const ProcessType &process, Token wanted)
@brief Compare the typed token with a pinned descriptor before borrowing its record. Rejects a token from any prior task lifetime.
```

<a id="process-of-89c0de5e6"></a>
#### `xv::process::TaskRecordManager::of`

[Source](../../../kernel/services/process/modules/manager/records/bindings.cppm#L51)

```doxygen
@fn static Record &xv::process::TaskRecordManager::of(const ProcessType &process)
@brief Borrow a record of a pinned descriptor through its fixed binding slot. This path performs no allocation, locking or registry lookup.
```

<a id="process-attach-895ca7ae9"></a>
#### `xv::process::TaskRecordManager::attach`

[Source](../../../kernel/services/process/modules/manager/records/bindings.cppm#L31)

```doxygen
@fn static void xv::process::TaskRecordManager::attach(TaskRecordBindings &bindings, Record &record)
@brief Bind a record in manager-owned storage before publishing the task. The record must outlive task access.
```

### `modules/manager/storage/paged_process_store.cppm`

<a id="process-pagedprocessstore-8ee4f9be1"></a>
#### `PagedProcessStore`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L26)

```doxygen
@brief Slab-backed ProcessStore with a positive-ID index and stable nodes holding descriptors,
family records and reserved poll waits.
```

<a id="process-pagedprocessstore-36d7dccfe"></a>
#### `xv::process::PagedProcessStore::PagedProcessStore`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L30)

```doxygen
@fn constexpr xv::process::PagedProcessStore::PagedProcessStore() = default
@brief Construct an empty registry. Call initialize() before allocating descriptors.
```

<a id="process-name-e0c84c233"></a>
#### `xv::process::PagedProcessStore::name`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L32)

```doxygen
@fn const char *xv::process::PagedProcessStore::name() const override
@brief Return a static name for the storage implementation.
```

<a id="process-initialize-c6e57bdb3"></a>
#### `xv::process::PagedProcessStore::initialize`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L37)

```doxygen
@fn void xv::process::PagedProcessStore::initialize() override
@brief Initialize storage before allocating or looking up descriptors.
```

<a id="process-allocate-2089abdd7"></a>
#### `xv::process::PagedProcessStore::allocate`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L38)

```doxygen
@fn Process *xv::process::PagedProcessStore::allocate(int pid = 0) override
@brief Allocate a descriptor for a nonnegative ID. Returns nullptr on failure, or a descriptor
with its process lock held.
```

<a id="process-allocate-kernel-execution-552705f57"></a>
#### `xv::process::PagedProcessStore::allocate_kernel_execution`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L39)

```doxygen
@fn Process *xv::process::PagedProcessStore::allocate_kernel_execution(int task_id) override
@brief Allocate a descriptor for a negative kernel task ID. Returns nullptr on failure, or a
descriptor with its process lock held.
```

<a id="process-release-567a0d992"></a>
#### `xv::process::PagedProcessStore::release`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L40)

```doxygen
@fn void xv::process::PagedProcessStore::release(Process *process) override
@brief Retire a descriptor whose execution and resource ownership have been disposed of.
Consumes the caller-held process lock and invalidates the pointer.
```

<a id="process-find-9ba4ab416"></a>
#### `xv::process::PagedProcessStore::find`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L41)

```doxygen
@fn Process *xv::process::PagedProcessStore::find(ProcessPredicate &predicate) override
@brief Return the first descriptor accepted by the predicate with the process lock held, or
nullptr. The caller releases the returned lock.
```

<a id="process-find-pid-6dab1bac2"></a>
#### `xv::process::PagedProcessStore::find_pid`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L42)

```doxygen
@fn Process *xv::process::PagedProcessStore::find_pid(int pid) override
@brief Look up a positive registered task ID in storage. Returns a descriptor with its process
lock held or nullptr.
```

<a id="process-visit-ad9f10df4"></a>
#### `xv::process::PagedProcessStore::visit`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L44)

```doxygen
@fn void xv::process::PagedProcessStore::visit(ProcessVisitor &visitor) override
@brief Visit registered descriptors synchronously with both the registry and current
descriptor locks held. The visitor may not sleep or reenter storage.
```

<a id="process-family-record-e13dd12b1"></a>
#### `xv::process::PagedProcessStore::family_record`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L45)

```doxygen
@fn FamilyRecord &xv::process::PagedProcessStore::family_record(Process &process) override
@brief Borrow the descriptor's stable family record. Access to the record must obey the family
manager's locking rules.
```

<a id="process-count-2a13dc253"></a>
#### `xv::process::PagedProcessStore::count`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L46)

```doxygen
@fn unsigned long xv::process::PagedProcessStore::count() const override
@brief Return a synchronized snapshot of the number of descriptors in storage.
```

<a id="process-find_token-57a41bc4e"></a>
#### `xv::process::PagedProcessStore::find_token`

[Source](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L43)

```doxygen
@fn Process *xv::process::PagedProcessStore::find_token(ProcessToken token) override
@brief Find and lock a live descriptor, then verify the token serial. Positive task IDs use the existing PID index.
```

### `modules/manager/storage/platform.cppm`

<a id="process-create-scheduling-task-a5aa631bc"></a>
#### `xv::process::detail::create_scheduling_task`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L8)

```doxygen
@fn xv::scheduling::Task *xv::process::detail::create_scheduling_task(xv::scheduling::Execution)
@brief Register an execution callback with the scheduler and return its task handle, or nullptr
on allocation failure.
```

<a id="process-destroy-scheduling-task-fc61d9f0a"></a>
#### `xv::process::detail::destroy_scheduling_task`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L9)

```doxygen
@fn void xv::process::detail::destroy_scheduling_task(xv::scheduling::Task &)
@brief Release an inactive scheduler task after its execution has been retired.
```

<a id="process-scheduling-task-retirable-5ebc5522a"></a>
#### `xv::process::detail::scheduling_task_retirable`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L10)

```doxygen
@fn bool xv::process::detail::scheduling_task_retirable(const xv::scheduling::Task &)
@brief Return whether the scheduler has released execution ownership of this task.
```

<a id="process-arm-deadline-timer-ab4e82d5e"></a>
#### `xv::process::detail::arm_deadline_timer`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L11)

```doxygen
@fn void xv::process::detail::arm_deadline_timer(unsigned long milliseconds)
@brief Program the local deadline source for an absolute monotonic millisecond value. ~0UL means
there is no deadline to arm.
```

<a id="process-synchronize-kernel-mappings-41b310a19"></a>
#### `xv::process::detail::synchronize_kernel_mappings`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L12)

```doxygen
@fn void xv::process::detail::synchronize_kernel_mappings()
@brief Refresh local kernel address translations before following recyclable kernel stack
addresses.
```

<a id="process-initialize-process-objects-7d233fbcf"></a>
#### `xv::process::detail::initialize_process_objects`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L13)

```doxygen
@fn void xv::process::detail::initialize_process_objects(unsigned long bytes, unsigned long alignment)
@brief Initialize the descriptor object cache for the requested size and alignment.
```

<a id="process-allocate-process-object-caa4a1fb9"></a>
#### `xv::process::detail::allocate_process_object`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L14)

```doxygen
@fn void *xv::process::detail::allocate_process_object()
@brief Allocate a descriptor backing object from the initialized cache, or return nullptr on
failure.
```

<a id="process-free-process-object-9ac05fbc4"></a>
#### `xv::process::detail::free_process_object`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L15)

```doxygen
@fn void xv::process::detail::free_process_object(void *object)
@brief Return a descriptor backing object to the cache after its contents have been destroyed.
```

<a id="process-allocate-process-page-1bc0ba0dd"></a>
#### `xv::process::detail::allocate_process_page`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L16)

```doxygen
@fn void *xv::process::detail::allocate_process_page()
@brief Allocate one memory page for internal process-service storage, or return nullptr on
failure.
```

<a id="process-free-process-page-8ef1db666"></a>
#### `xv::process::detail::free_process_page`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L17)

```doxygen
@fn void xv::process::detail::free_process_page(void *page)
@brief Release a page previously allocated by allocate_process_page().
```

<a id="process-allocate-kernel-stack-4d439cafa"></a>
#### `xv::process::detail::allocate_kernel_stack`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L18)

```doxygen
@fn unsigned long xv::process::detail::allocate_kernel_stack()
@brief Allocate a kernel stack through memory and return its base virtual address, or zero on
failure.
```

<a id="process-free-kernel-stack-f09475edb"></a>
#### `xv::process::detail::free_kernel_stack`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L19)

```doxygen
@fn void xv::process::detail::free_kernel_stack(unsigned long address)
@brief Release the kernel stack at the supplied base address after all execution has left it.
```

<a id="process-storage-fail-13d95207b"></a>
#### `xv::process::detail::storage_fail`

[Source](../../../kernel/services/process/modules/manager/storage/platform.cppm#L20)

```doxygen
@fn void xv::process::detail::storage_fail(const char *message)
@brief Report an unrecoverable process-storage invariant violation and stop the kernel.
```

### `modules/manager/storage/process_store.cppm`

<a id="process-processvisitor-bb508364e"></a>
#### `ProcessVisitor`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L12)

```doxygen
@brief Callback interface for iterating over a storage registry.
```

<a id="process-visit-7ac2c69bd"></a>
#### `xv::process::ProcessVisitor::visit`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L16)

```doxygen
@fn virtual void xv::process::ProcessVisitor::visit(Process &process) = 0
@brief Receive a borrowed, locked descriptor during a storage scan. Do not sleep or reenter storage.
```

<a id="process-processpredicate-eb31b6988"></a>
#### `ProcessPredicate`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L23)

```doxygen
@brief Callback interface for selecting a process while scanning storage.
```

<a id="process-matches-b5a85ac15"></a>
#### `xv::process::ProcessPredicate::matches`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L27)

```doxygen
@fn virtual bool xv::process::ProcessPredicate::matches(Process &process) = 0
@brief Test a borrowed, locked descriptor. Do not sleep, unlock it or reenter storage.
```

<a id="process-processstore-8898d9d3b"></a>
#### `ProcessStore`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L37)

```doxygen
@brief Abstract lifetime and lookup contract for stable process descriptors. Successful
allocations and lookups transfer a held process lock to the caller.
```

<a id="process-name-b9225ca5c"></a>
#### `xv::process::ProcessStore::name`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L41)

```doxygen
@fn virtual const char *xv::process::ProcessStore::name() const = 0
@brief Return a static name for the storage implementation.
```

<a id="process-initialize-49477b30d"></a>
#### `xv::process::ProcessStore::initialize`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L42)

```doxygen
@fn virtual void xv::process::ProcessStore::initialize() = 0
@brief Initialize storage before allocating or looking up descriptors.
```

<a id="process-allocate-6fa43150a"></a>
#### `xv::process::ProcessStore::allocate`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L43)

```doxygen
@fn virtual Process *xv::process::ProcessStore::allocate(int pid = 0) = 0
@brief Allocate a descriptor for a nonnegative ID. Returns nullptr on failure, or a descriptor
with its process lock held.
```

<a id="process-allocate-kernel-execution-480bca82c"></a>
#### `xv::process::ProcessStore::allocate_kernel_execution`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L44)

```doxygen
@fn virtual Process *xv::process::ProcessStore::allocate_kernel_execution(int task_id) = 0
@brief Allocate a descriptor for a negative kernel task ID. Returns nullptr on failure, or a
descriptor with its process lock held.
```

<a id="process-release-aac0acb83"></a>
#### `xv::process::ProcessStore::release`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L45)

```doxygen
@fn virtual void xv::process::ProcessStore::release(Process *process) = 0
@brief Retire a descriptor whose execution and resource ownership have been disposed of.
Consumes the caller-held process lock and invalidates the pointer.
```

<a id="process-find-63e3cfe5a"></a>
#### `xv::process::ProcessStore::find`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L46)

```doxygen
@fn virtual Process *xv::process::ProcessStore::find(ProcessPredicate &predicate) = 0
@brief Return the first descriptor accepted by the predicate with the process lock held, or
nullptr. The caller releases the returned lock.
```

<a id="process-find-pid-6610780fe"></a>
#### `xv::process::ProcessStore::find_pid`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L47)

```doxygen
@fn virtual Process *xv::process::ProcessStore::find_pid(int pid) = 0
@brief Look up a positive registered task ID in storage. Returns a descriptor with its process
lock held or nullptr.
```

<a id="process-visit-c72d2ca81"></a>
#### `xv::process::ProcessStore::visit`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L49)

```doxygen
@fn virtual void xv::process::ProcessStore::visit(ProcessVisitor &visitor) = 0
@brief Visit all registry entries with the registry and descriptor locks held. The callback must not sleep or reenter storage.
```

<a id="process-family-record-5860c0654"></a>
#### `xv::process::ProcessStore::family_record`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L50)

```doxygen
@fn virtual FamilyRecord &xv::process::ProcessStore::family_record(Process &process) = 0
@brief Borrow the descriptor's stable family record. Access to the record must obey the family
manager's locking rules.
```

<a id="process-count-3fbe049cd"></a>
#### `xv::process::ProcessStore::count`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L51)

```doxygen
@fn virtual unsigned long xv::process::ProcessStore::count() const = 0
@brief Return a synchronized snapshot of the number of descriptors in storage.
```

<a id="process-construct-4c5b85380"></a>
#### `xv::process::ProcessStore::prepare`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L57)

```doxygen
@fn static void xv::process::ProcessStore::prepare(Process &process, ProcessToken token)
@brief Initialize task identity and initial lifecycle state, and leave the process lock held.
```

<a id="process-has-pid-8bc24c83f"></a>
#### `xv::process::ProcessStore::has_pid`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L58)

```doxygen
@fn static bool xv::process::ProcessStore::has_pid(const Process &process, int pid)
@brief Check that the live descriptor still carries the requested task ID.
```

<a id="process-destroy-abc54eb99"></a>
#### `xv::process::ProcessStore::destroy_scheduling_task`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L59)

```doxygen
@fn static void xv::process::ProcessStore::destroy_scheduling_task(Process &process)
@brief Destroy the scheduler task after retirement. Process storage destroys the descriptor and records.
```

<a id="process-lock-585196951"></a>
#### `xv::process::ProcessStore::lock`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L60)

```doxygen
@fn static void xv::process::ProcessStore::lock(Process &process)
@brief Acquire the descriptor's process lock.
```

<a id="process-unlock-334f22830"></a>
#### `xv::process::ProcessStore::unlock`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L61)

```doxygen
@fn static void xv::process::ProcessStore::unlock(Process &process)
@brief Release the descriptor's process lock.
```

<a id="process-retire-b77d31037"></a>
#### `xv::process::ProcessStore::retire`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L62)

```doxygen
@fn static void xv::process::ProcessStore::retire(Process &process, const FamilyRecord &family)
@brief Check that scheduler ownership, group and family links and wait registrations are gone.
Mark the descriptor unused and release the process lock.
```

<a id="process-registered-6b8178849"></a>
#### `xv::process::ProcessStore::registered`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L63)

```doxygen
@fn static bool xv::process::ProcessStore::registered(const Process &process)
@brief Check whether the descriptor still has an ordinary channel-wait registration.
```

<a id="process-set-stack-48e2d8e1b"></a>
#### `xv::process::ProcessStore::set_stack`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L64)

```doxygen
@fn static void xv::process::ProcessStore::set_stack(Process &process, unsigned long address)
@brief Associate the descriptor with its allocated kernel stack virtual address.
```

<a id="process-find_token-5333f2938"></a>
#### `xv::process::ProcessStore::find_token`

[Source](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L48)

```doxygen
@fn virtual Process *xv::process::ProcessStore::find_token(ProcessToken token) = 0
@brief Resolve a durable token to a live descriptor with its process lock held. Returns nullptr after retirement, even if the task ID or storage address was reused.
```

### `modules/manager/threads/thread_records.cppm`

<a id="process-processresources-cd709f564"></a>
#### `ProcessResources`

[Source](../../../kernel/services/process/modules/manager/threads/thread_records.cppm#L17)

```doxygen
@brief Resources shared by all user execution contexts in a thread group. The manager
coordinates group transitions and final release.
```

### `modules/manager/wait/wait_channels.cppm`

<a id="process-waitchannels-5f3cdda76"></a>
#### `WaitChannels`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L13)

```doxygen
@brief Channel registry for sleeping tasks, poll subscribers and poll deadlines. Channels are
opaque keys kept live by their callers.
```

<a id="process-waitchannels-4cde6eeba"></a>
#### `xv::process::WaitChannels::WaitChannels`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L17)

```doxygen
@fn constexpr explicit xv::process::WaitChannels::WaitChannels(SchedulerRequests scheduler)
@brief Construct the registry using the scheduler requests for runnable and suspend
transitions.
```

<a id="process-initialize-a7213f9b6"></a>
#### `xv::process::WaitChannels::initialize`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L21)

```doxygen
@fn void xv::process::WaitChannels::initialize()
@brief Initialize the channel bucket and deadline locks before admitting waits.
```

<a id="process-prepare-c74d404d4"></a>
#### `xv::process::WaitChannels::prepare`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L22)

```doxygen
@fn void xv::process::WaitChannels::prepare(Process &process, void *channel, bool interruptible = false)
@brief Replace any previous channel registration and arm a wait for a nonnull channel. Hold
the external condition lock around the check and this call.
```

<a id="process-cancel-fc8ad64de"></a>
#### `xv::process::WaitChannels::cancel`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L23)

```doxygen
@fn void xv::process::WaitChannels::cancel(Process &process)
@brief Remove the task's prior channel registration if it is still present. The caller must
not already hold the process lock.
```

<a id="process-sleep-c842a85dc"></a>
#### `xv::process::WaitChannels::sleep`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L24)

```doxygen
@fn void xv::process::WaitChannels::sleep(Process &process)
@brief Suspend the current task if its prepared wait is still armed. Call after releasing the
external condition lock.
```

<a id="process-wake-8380e2250"></a>
#### `xv::process::WaitChannels::wake`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L25)

```doxygen
@fn void xv::process::WaitChannels::wake(void *channel, bool one_process = false)
@brief Wake matching ordinary sleepers and notify poll subscribers. one_process limits
ordinary sleepers to one, while matching poll subscriptions are still notified.
```

<a id="process-subscribe-8951a8012"></a>
#### `xv::process::WaitChannels::subscribe`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L26)

```doxygen
@fn void xv::process::WaitChannels::subscribe(PollEntry &entry, void *channel)
@brief Link a poll entry to a channel. The entry and its owner must remain live until
unsubscribe().
```

<a id="process-unsubscribe-53c6bb99c"></a>
#### `xv::process::WaitChannels::unsubscribe`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L27)

```doxygen
@fn void xv::process::WaitChannels::unsubscribe(PollEntry &entry)
@brief Remove a poll entry so no later channel notification can use it.
```

<a id="process-arm-timer-b3d995798"></a>
#### `xv::process::WaitChannels::arm_timer`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L28)

```doxygen
@fn void xv::process::WaitChannels::arm_timer(PollWait &wait, unsigned long deadline)
@brief Set or replace the poll wait's absolute monotonic deadline in milliseconds.
```

<a id="process-remove-timer-f91f2619e"></a>
#### `xv::process::WaitChannels::remove_timer`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L29)

```doxygen
@fn void xv::process::WaitChannels::remove_timer(PollWait &wait)
@brief Cancel the wait's poll deadline and update the next deadline cache.
```

<a id="process-expire-timers-64d3c5f17"></a>
#### `xv::process::WaitChannels::expire_timers`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L30)

```doxygen
@fn void xv::process::WaitChannels::expire_timers(unsigned long milliseconds)
@brief Wake poll waits whose deadlines are at or before the supplied monotonic millisecond
timestamp.
```

<a id="process-next-timer-315f7e5b9"></a>
#### `xv::process::WaitChannels::next_timer`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L31)

```doxygen
@fn unsigned long xv::process::WaitChannels::next_timer()
@brief Return the earliest scheduled deadline in milliseconds or ~0UL if none is armed.
```

<a id="process-wait-channels-831186f9f"></a>
#### `xv::process::wait_channels`

[Source](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L59)

```doxygen
@fn WaitChannels &xv::process::wait_channels()
@brief Borrow the wait registry owned by the process service assembly.
```

## Signals

### `modules/signals/pending.cppm`

<a id="process-supported-signal-d5bd4c0fd"></a>
#### `xv::process::supported_signal`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L9)

```doxygen
@fn inline constexpr bool xv::process::supported_signal(int signal)
@brief Check whether the supplied standard signal number is implemented by the process service.
```

<a id="process-pendingsignals-c884d0f7d"></a>
#### `PendingSignals`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L20)

```doxygen
@brief Per-thread pending state and optionally shared group dispositions.
@details Standard signals coalesce in bit masks. Disposition and group-list changes use the
table lock, and atomic access publishes status to wakeup probes.
```

<a id="process-supportedmask-2066e0776"></a>
#### `SupportedMask`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L24)

```doxygen
@brief Mask of standard signals supported by this kernel.
```

<a id="process-unmaskable-6e8690962"></a>
#### `Unmaskable`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L29)

```doxygen
@brief Signals that remain deliverable through any blocked mask.
```

<a id="process-action-931cc7ed2"></a>
#### `Action`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L31)

```doxygen
@brief User handler address, mask, behavior flags and return trampoline for one signal.
```

<a id="process-dispositions-bf00bc941"></a>
#### `Dispositions`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L39)

```doxygen
@brief Shared group action table, pending group bits and active thread membership protected by
its lock.
```

<a id="process-pendingsignals-3cdf34316"></a>
#### `xv::process::PendingSignals::PendingSignals`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L49)

```doxygen
@fn constexpr xv::process::PendingSignals::PendingSignals() = default
@brief Create empty pending state with default dispositions and no blocked signals.
```

<a id="process-post-3839882af"></a>
#### `xv::process::PendingSignals::post`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L53)

```doxygen
@fn inline bool xv::process::PendingSignals::post(int signal)
@brief Post a thread-directed signal. Returns false for unsupported numbers. Supported signals
coalesce, and stop and continue postings discard conflicting pending bits.
```

<a id="process-pending-1c5d2e0bc"></a>
#### `xv::process::PendingSignals::pending`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L84)

```doxygen
@fn inline unsigned xv::process::PendingSignals::pending() const
@brief Return the thread's pending bits after removing ignored dispositions. This view
includes blocked pending bits.
```

<a id="process-post-process-8d1e74f3f"></a>
#### `xv::process::PendingSignals::post_process`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L90)

```doxygen
@fn inline bool xv::process::PendingSignals::post_process(int signal, bool queue = true)
@brief Apply group-wide stop or continue side effects. Set queue to false to omit the actual
pending signal bit while still applying job-control effects.
```

<a id="process-process-pending-ff41764a5"></a>
#### `xv::process::PendingSignals::process_pending`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L141)

```doxygen
@fn inline unsigned xv::process::PendingSignals::process_pending() const
@brief Return group-directed signal bits still awaiting selection by an eligible member.
```

<a id="process-group-stop-signal-4c7cbd80a"></a>
#### `xv::process::PendingSignals::group_stop_signal`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L146)

```doxygen
@fn inline int xv::process::PendingSignals::group_stop_signal() const
@brief Return the published group stop signal or zero when no group stop is active.
```

<a id="process-request-group-stop-a7691f4b0"></a>
#### `xv::process::PendingSignals::request_group_stop`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L151)

```doxygen
@fn inline void xv::process::PendingSignals::request_group_stop(int signal)
@brief Publish a group stop for an eligible, deliverable default stop signal, if a stop is not
already pending.
```

<a id="process-deactivate-df782928e"></a>
#### `xv::process::PendingSignals::deactivate`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L167)

```doxygen
@fn inline bool xv::process::PendingSignals::deactivate()
@brief Exclude this thread from group-directed delivery and requeue its claimed but
undelivered process signals. Returns whether any were requeued.
```

<a id="process-clear-resume-0b0285a19"></a>
#### `xv::process::PendingSignals::clear_resume`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L181)

```doxygen
@fn inline void xv::process::PendingSignals::clear_resume()
@brief Clear the separate resume notification for this thread.
```

<a id="process-disposition-c751b18ad"></a>
#### `xv::process::PendingSignals::disposition`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L187)

```doxygen
@fn inline int xv::process::PendingSignals::disposition(int signal, int action)
@brief Set a legacy default or ignore disposition. Returns the previous legacy disposition, or
-1 for an unsupported change.
```

<a id="process-inherit-dispositions-4b1108956"></a>
#### `xv::process::PendingSignals::inherit_dispositions`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L201)

```doxygen
@fn inline void xv::process::PendingSignals::inherit_dispositions(const PendingSignals &parent)
@brief Copy parent dispositions and thread mask into a separate table for a new process.
Pending signals are not inherited.
```

<a id="process-share-dispositions-c11af2c34"></a>
#### `xv::process::PendingSignals::share_dispositions`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L224)

```doxygen
@fn inline void xv::process::PendingSignals::share_dispositions(PendingSignals &parent)
@brief Link a new thread to the parent's group disposition table and copy the parent mask. The
table owner must remain live until shared members detach.
```

<a id="process-mask-bca6682ea"></a>
#### `xv::process::PendingSignals::mask`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L246)

```doxygen
@fn inline unsigned xv::process::PendingSignals::mask() const
@brief Return the calling descriptor's blocked-signal mask.
```

<a id="process-handled-7f27e7644"></a>
#### `xv::process::PendingSignals::handled`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L251)

```doxygen
@fn inline unsigned xv::process::PendingSignals::handled() const
@brief Return the shared mask of signals with a user handler installed.
```

<a id="process-set-mask-87934800e"></a>
#### `xv::process::PendingSignals::set_mask`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L256)

```doxygen
@fn inline void xv::process::PendingSignals::set_mask(unsigned value)
@brief Replace the blocked mask, filtering unsupported bits and discarding SIGKILL and SIGSTOP.
```

<a id="process-deliverable-70624b4a7"></a>
#### `xv::process::PendingSignals::deliverable`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L261)

```doxygen
@fn inline unsigned xv::process::PendingSignals::deliverable() const
@brief Return pending thread bits that are not blocked.
```

<a id="process-interrupting-2093b0e2a"></a>
#### `xv::process::PendingSignals::interrupting`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L266)

```doxygen
@fn inline bool xv::process::PendingSignals::interrupting() const
@brief Test whether a fatal signal, job-control stop or caught signal can interrupt the task.
The check can claim eligible group bits.
```

<a id="process-caught-signal-13c560e36"></a>
#### `xv::process::PendingSignals::caught_signal`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L271)

```doxygen
@fn inline int xv::process::PendingSignals::caught_signal() const
@brief Return an eligible deliverable signal with a user handler, or zero. The check can claim
eligible group bits without consuming delivery.
```

<a id="process-continuing-d5d3c22e5"></a>
#### `xv::process::PendingSignals::continuing`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L280)

```doxygen
@fn inline bool xv::process::PendingSignals::continuing() const
@brief Return whether pending SIGCONT or a separate resume notification requires the thread to
resume.
```

<a id="process-consume-cfc6c9356"></a>
#### `xv::process::PendingSignals::consume`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L286)

```doxygen
@fn inline void xv::process::PendingSignals::consume(int signal)
@brief Remove the pending bit and any matching group claim for a valid signal number.
```

<a id="process-action-428d0d7de"></a>
#### `xv::process::PendingSignals::action`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L293)

```doxygen
@fn inline Action xv::process::PendingSignals::action(int signal, unsigned long *generation = nullptr) const
@brief Copy a valid signal's action under the disposition lock. Optionally return the table
generation for conditional updates.
```

<a id="process-set-action-9e423b329"></a>
#### `xv::process::PendingSignals::set_action`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L304)

```doxygen
@fn inline void xv::process::PendingSignals::set_action(int signal, Action value)
@brief Install an action for a validated signal number. The caller checks syscall-level
restrictions before using this operation.
```

<a id="process-set-action-if-6cc5e4813"></a>
#### `xv::process::PendingSignals::set_action_if`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L310)

```doxygen
@fn inline bool xv::process::PendingSignals::set_action_if(int signal, Action value, unsigned long generation)
@brief Install an action for a validated signal only if the table generation is unchanged.
Returns false on a conflicting update.
```

<a id="process-take-handler-869b6f7c2"></a>
#### `xv::process::PendingSignals::take_handler`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L322)

```doxygen
@fn inline bool xv::process::PendingSignals::take_handler(int &signal, Action &action)
@brief Consume one deliverable caught signal and copy its action. Returns false if none is
available. A one-shot action is reset under the same lock.
```

<a id="process-on-exec-34fb7bba7"></a>
#### `xv::process::PendingSignals::on_exec`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L343)

```doxygen
@fn inline void xv::process::PendingSignals::on_exec()
@brief Reset caught dispositions to their defaults when committing a new executable. Ignored
dispositions remain in effect.
```

<a id="process-terminating-signal-1bb8ba436"></a>
#### `xv::process::PendingSignals::terminating_signal`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L357)

```doxygen
@fn inline int xv::process::PendingSignals::terminating_signal() const
@brief Return a deliverable default-fatal signal, or zero. The check can claim eligible group
bits.
```

<a id="process-stopmask-19c57f020"></a>
#### `StopMask`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L402)

```doxygen
@brief Signal numbers participating in the job-control stop protocol.
```

<a id="process-stopping-signal-c63f06a8a"></a>
#### `xv::process::PendingSignals::stopping_signal`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L405)

```doxygen
@fn inline int xv::process::PendingSignals::stopping_signal() const
@brief Return the active group stop or a deliverable default stop signal, or zero. The check
can claim eligible group bits.
```

<a id="process-consume-continue-f50c332af"></a>
#### `xv::process::PendingSignals::consume_continue`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L430)

```doxygen
@fn inline void xv::process::PendingSignals::consume_continue()
@brief Clear both the separate resume notification and the pending SIGCONT bit.
```

<a id="process-take-stop-b8ca66284"></a>
#### `xv::process::PendingSignals::take_stop`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L436)

```doxygen
@fn inline int xv::process::PendingSignals::take_stop()
@brief Return an active group stop or consume one eligible thread stop signal. Returns zero
when neither exists.
```

<a id="process-reset-4c52dda8d"></a>
#### `xv::process::PendingSignals::reset`

[Source](../../../kernel/services/process/modules/signals/pending.cppm#L467)

```doxygen
@fn inline void xv::process::PendingSignals::reset()
@brief Detach from shared dispositions and clear local signal state before publication or
after retirement. Shared-table owners may reset only after their members have detached.
```

## Task record operations

<a id="process-manager-process-id-9c3920097"></a>
#### `xv::process::internal::process_id`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L31)

```doxygen
@fn int xv::process::internal::process_id(const Process &process)
@brief Return the thread-group PID, falling back to a valid thread ID before group setup.
```

<a id="process-manager-group-leader-f0b6ecf25"></a>
#### `xv::process::internal::group_leader`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L32)

```doxygen
@fn Process & xv::process::internal::group_leader(Process &process)
@brief Borrow the current thread-group leader, or the task itself before group setup.
```

<a id="process-manager-threaded-group-cedc85a7e"></a>
#### `xv::process::internal::threaded_group`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L33)

```doxygen
@fn bool xv::process::internal::threaded_group(const Process &process)
@brief Read whether the group entered threaded mode with acquire ordering.
```

<a id="process-manager-group-exit-requested-072335b9d"></a>
#### `xv::process::internal::group_exit_requested`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L34)

```doxygen
@fn bool xv::process::internal::group_exit_requested(const Process &process)
@brief Check whether a group exit request has been published with acquire ordering.
```

<a id="process-manager-exec-stopped-a5be22c78"></a>
#### `xv::process::internal::exec_stopped`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L35)

```doxygen
@fn bool xv::process::internal::exec_stopped(const Process &process)
@brief Check whether another thread owns the thread-group exec operation.
```

<a id="process-manager-request-group-exit-3b1f02465"></a>
#### `xv::process::internal::request_group_exit`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L36)

```doxygen
@fn void xv::process::internal::request_group_exit(Process &process, int status, int signal)
@brief Publish the threaded group exit status and signal. The first request wins.
```

<a id="process-manager-user-address-space-d3da3b820"></a>
#### `xv::process::internal::user_address_space`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L39)

```doxygen
@fn xv::memory::AddressSpace * xv::process::internal::user_address_space(const Process &process)
@brief Borrow the user address space, returning null before the resources exist.
```

<a id="process-manager-credential-snapshot-05fb55fe3"></a>
#### `xv::process::internal::credential_snapshot`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L40)

```doxygen
@fn xv::process_abi::CredentialState xv::process::internal::credential_snapshot(const Process &process)
@brief Read a value snapshot of the credentials, defaulting before the resources exist.
```

<a id="process-manager-file-context-2278f7771"></a>
#### `xv::process::internal::file_context`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L47)

```doxygen
@fn xv::fs::ProcessFiles & xv::process::internal::file_context(Process &process)
@brief Borrow the filesystem-owned file context of an initialized process.
```

<a id="process-manager-mark-filesystem-worker-b8f7cd473"></a>
#### `xv::process::internal::mark_filesystem_worker`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L50)

```doxygen
@fn void xv::process::internal::mark_filesystem_worker(Process &process)
@brief Mark the task as performing filesystem work.
```

<a id="process-manager-filesystem-worker-dae22dc9d"></a>
#### `xv::process::internal::filesystem_worker`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L51)

```doxygen
@fn bool xv::process::internal::filesystem_worker(const Process &process)
@brief Read the filesystem-work marker for the task.
```

<a id="process-manager-scheduling-task-0c138db3f"></a>
#### `xv::process::internal::scheduling_task`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L53)

```doxygen
@fn xv::scheduling::Task * xv::process::internal::scheduling_task(const Process &process)
@brief Borrow the scheduler task while the caller protects its lifetime.
```

<a id="process-manager-kernel-stack-cf3a05a36"></a>
#### `xv::process::internal::kernel_stack`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L54)

```doxygen
@fn unsigned long xv::process::internal::kernel_stack(const Process &process)
@brief Return the base virtual address of the task kernel stack.
```

<a id="process-manager-trap-frame-address-294198110"></a>
#### `xv::process::internal::trap_frame_address`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L55)

```doxygen
@fn unsigned long xv::process::internal::trap_frame_address(const Process &process)
@brief Return the user-mapped trap-frame address for the current thread slot.
```

<a id="process-manager-registers-5bb49da24"></a>
#### `xv::process::internal::registers`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L56)

```doxygen
@fn TrapFrame * xv::process::internal::registers(Process &process)
@brief Borrow the trap frame. Register updates follow execution locking rules.
```

<a id="process-manager-switch-context-2581914e1"></a>
#### `xv::process::internal::switch_context`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L57)

```doxygen
@fn Context & xv::process::internal::switch_context(Process &process)
@brief Borrow the saved kernel context for switching while holding the task lock.
```

<a id="process-manager-begin-cpu-accounting-b1048dc56"></a>
#### `xv::process::internal::begin_cpu_accounting`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L58)

```doxygen
@fn void xv::process::internal::begin_cpu_accounting(Process &process, unsigned long ticks)
@brief Record dispatch start ticks while the caller holds the task lock.
```

<a id="process-manager-end-cpu-accounting-7de4a0f4c"></a>
#### `xv::process::internal::end_cpu_accounting`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L59)

```doxygen
@fn void xv::process::internal::end_cpu_accounting(Process &process, unsigned long ticks)
@brief Accumulate elapsed dispatch ticks and clear the recorded start.
```

<a id="process-manager-create-process-image-247ff370a"></a>
#### `xv::process::internal::create_process_image`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L60)

```doxygen
@fn bool xv::process::internal::create_process_image(Process &process, xv::memory::AddressSpace &image, bool describe)
@brief Ask the memory service to build an image for the thread trap frame and user-info page.
```

<a id="process-manager-reset-exec-signals-217bcd6b4"></a>
#### `xv::process::internal::reset_exec_signals`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L61)

```doxygen
@fn void xv::process::internal::reset_exec_signals(Process &process)
@brief Reset signal dispositions and obsolete signal-frame state at exec commit.
```

<a id="process-manager-save-exec-snapshot-e18ebe484"></a>
#### `xv::process::internal::save_exec_snapshot`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L62)

```doxygen
@fn void xv::process::internal::save_exec_snapshot(Process &process, ExecSnapshot &snapshot)
@brief Exchange the exec snapshot while the caller holds the task lock.
```

<a id="process-manager-is-killed-328d5142e"></a>
#### `xv::process::internal::SignalOperations::is_killed`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L67)

```doxygen
@fn bool xv::process::internal::SignalOperations::is_killed(const Process &process)
@brief Check termination, exec stop and signal interruption under the task lock. Record caught syscall interruptions.
```

<a id="process-manager-request-kill-4707470af"></a>
#### `xv::process::internal::SignalOperations::request_kill`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L68)

```doxygen
@fn void xv::process::internal::SignalOperations::request_kill(Process &process)
@brief Set the kill marker while holding the task lock.
```

<a id="process-manager-termination-status-527578a97"></a>
#### `xv::process::internal::SignalOperations::termination_status`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L69)

```doxygen
@fn int xv::process::internal::SignalOperations::termination_status(const Process &process, int *signal)
@brief Derive the termination status from the group exit request or pending fatal signal and optionally report its number.
```

<a id="process-manager-stop-requested-d72e399f2"></a>
#### `xv::process::internal::SignalOperations::stop_requested`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L70)

```doxygen
@fn bool xv::process::internal::SignalOperations::stop_requested(const Process &process)
@brief Check for a pending signal that stops the task.
```

<a id="process-manager-action-9198ae537"></a>
#### `xv::process::internal::SignalOperations::action`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L71)

```doxygen
@fn int xv::process::internal::SignalOperations::action(Process &process, int signal, unsigned long address, unsigned long old, unsigned long restorer)
@brief Read or update a signal disposition. Interpret user addresses in the caller address space.
```

<a id="process-manager-mask-090d90c4a"></a>
#### `xv::process::internal::SignalOperations::mask`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L73)

```doxygen
@fn int xv::process::internal::SignalOperations::mask(Process &process, int how, unsigned long address, unsigned long old)
@brief Read or update the thread signal mask.
```

<a id="process-manager-pending-7c4175663"></a>
#### `xv::process::internal::SignalOperations::pending`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L74)

```doxygen
@fn int xv::process::internal::SignalOperations::pending(Process &process, unsigned long address)
@brief Copy the masked set of pending signals to user space.
```

<a id="process-manager-suspend-011dc3a3c"></a>
#### `xv::process::internal::SignalOperations::suspend`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L75)

```doxygen
@fn int xv::process::internal::SignalOperations::suspend(Process &process, unsigned long address)
@brief Temporarily replace the mask and wait for a catchable signal.
```

<a id="process-manager-enter-handler-bf25578da"></a>
#### `xv::process::internal::SignalOperations::enter_handler`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L76)

```doxygen
@fn bool xv::process::internal::SignalOperations::enter_handler(Process &process)
@brief Build a user signal frame for pending delivery. Return normally if there is no handler to enter.
```

<a id="process-manager-return-from-handler-24c31250b"></a>
#### `xv::process::internal::SignalOperations::return_from_handler`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L77)

```doxygen
@fn unsigned long xv::process::internal::SignalOperations::return_from_handler(Process &process)
@brief Validate and restore the most recent user signal frame, or return an error if it is invalid.
```

<a id="process-manager-begin-system-call-36f402660"></a>
#### `xv::process::internal::SignalOperations::begin_system_call`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L78)

```doxygen
@fn void xv::process::internal::SignalOperations::begin_system_call(Process &process)
@brief Clear the signal interruption marker for the new system call.
```

<a id="process-manager-finish-system-call-01d900cb5"></a>
#### `xv::process::internal::SignalOperations::finish_system_call`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L79)

```doxygen
@fn long xv::process::internal::SignalOperations::finish_system_call(Process &process, unsigned flags, unsigned long argument, long result)
@brief Release file pins and resolve the syscall result, interruption, or restart.
```

<a id="process-manager-address-space-c59390bb7"></a>
#### `xv::process::internal::address_space`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L38)

```doxygen
@fn xv::memory::AddressSpace &xv::process::internal::address_space(const Process &process)
@brief Borrow the user address space of an initialized task for memory service requests.
```

<a id="process-manager-inherit-credentials-825a068b4"></a>
#### `xv::process::internal::inherit_credentials`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L41)

```doxygen
@fn void xv::process::internal::inherit_credentials(Process &child, const Process &parent)
@brief Copy the parent credential snapshot to the new task before publication.
```

<a id="process-manager-apply-exec-credentials-33ad43e20"></a>
#### `xv::process::internal::apply_exec_credentials`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L42)

```doxygen
@fn void xv::process::internal::apply_exec_credentials(Process &process, unsigned uid, unsigned gid, unsigned mode)
@brief Update effective and saved IDs from the committed executable owner, group and mode.
```

<a id="process-manager-set-credential-uid-ca8f7d937"></a>
#### `xv::process::internal::set_credential_uid`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L43)

```doxygen
@fn int xv::process::internal::set_credential_uid(Process &process, unsigned value, bool effective_only)
@brief Set the user ID under credential policy, optionally changing only the effective UID.
```

<a id="process-manager-set-credential-gid-a9278395e"></a>
#### `xv::process::internal::set_credential_gid`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L44)

```doxygen
@fn int xv::process::internal::set_credential_gid(Process &process, unsigned value, bool effective_only)
@brief Set the group ID under credential policy, optionally changing only the effective GID.
```

<a id="process-manager-set-credential-groups-d1c15251c"></a>
#### `xv::process::internal::set_credential_groups`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L45)

```doxygen
@fn int xv::process::internal::set_credential_groups(Process &process, const unsigned *groups, unsigned count)
@brief Replace the supplementary group list under credential policy.
```

<a id="process-manager-set-creation-mask-a97e8733e"></a>
#### `xv::process::internal::set_creation_mask`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L46)

```doxygen
@fn unsigned xv::process::internal::set_creation_mask(Process &process, unsigned mask)
@brief Change the file creation mask and return the prior mask.
```

<a id="process-manager-pin-file-1823b581f"></a>
#### `xv::process::internal::pin_file`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L48)

```doxygen
@fn xv::fs::File *xv::process::internal::pin_file(Process &process, int descriptor)
@brief Borrow a file for the system call, keeping it live if another thread closes the descriptor.
```

<a id="process-manager-clear-file-pins-101367341"></a>
#### `xv::process::internal::clear_file_pins`

[Source](../../../kernel/services/process/modules/manager/internal/api.cppm#L49)

```doxygen
@fn void xv::process::internal::clear_file_pins(Process &process)
@brief Release the file references pinned for the task operation.
```
