// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/process/advance_user_pc",
  "推进当前任务陷阱帧中的用户态指令地址。",
  "Advance the user instruction address in the current task's trap frame.")

XV_ROUTE_DESCRIPTION("/process/claim_terminal",
  "按会话权限规则关联控制终端。成功返回 0，失败返回负值。",
  "Assign a terminal to the calling session if permitted. Returns zero on success or a negative error.")

XV_ROUTE_DESCRIPTION("/process/copy_in",
  "从当前任务的用户地址或内核地址复制到内核缓冲区。成功返回 0，失败返回负值。",
  "Copy count bytes into a kernel buffer from a user address in the current task or a kernel address. Returns zero on success or a negative error.")

XV_ROUTE_DESCRIPTION("/process/copy_out",
  "把内核缓冲区的数据写入当前任务的用户地址或指定内核地址。",
  "Copy kernel-buffer data to a user address of the current task or a kernel destination.")

XV_ROUTE_DESCRIPTION("/process/cpu_id",
  "返回当前 hart 编号。需要保持本地身份稳定时应关闭中断。",
  "Return the current hart index. Read it with interrupts disabled when the result must stay local to the hart.")

XV_ROUTE_DESCRIPTION("/process/cpu_statistics",
  "复制指定 hart 的用户、系统、空闲和中断计数。索引超限时返回 false。",
  "Copy the requested hart's accounting counters into a kernel output reference. Returns false for an invalid hart index.")

XV_ROUTE_DESCRIPTION("/process/create_initial",
  "创建启动后的首个用户进程。",
  "Create the first userspace process after boot.")

XV_ROUTE_DESCRIPTION("/process/create_kernel_task",
  "在启动阶段发布常驻内核任务。任务使用内核栈，在内核态运行。",
  "Publish a permanent boot-time kernel task. It uses a kernel stack and never enters user mode or accepts user signals.")

XV_ROUTE_DESCRIPTION("/process/create_session",
  "为符合条件的调用方建立会话及进程组。成功返回新会话 ID，失败返回 -1。",
  "Make the caller a session and process-group leader. Returns the session identifier or -1.")

XV_ROUTE_DESCRIPTION("/process/create_thread",
  "在线程组内建立执行上下文。入口是用户指令地址，栈顶须 16 字节对齐，TLS 用于初始化线程指针。成功返回正 TID，失败返回负 errno。",
  "Start an execution context in the caller's thread group. Returns a positive TID or a negative errno value.")

XV_ROUTE_DESCRIPTION("/process/credentials_set_gid",
  "按权限修改有效 GID。root 在 effective_only 为 false 时还会修改真实和保存 GID。成功返回 0，无权限或 ID 无效返回 -1。",
  "Set the current group's effective GID and optionally real and saved GIDs. Returns zero or -1.")

XV_ROUTE_DESCRIPTION("/process/credentials_set_groups",
  "替换补充组。要求有效 UID 为 0，组数不超过 16，内核数组在调用期间有效。",
  "Replace the current group's supplementary GIDs using a kernel array, subject to root permissions and ABI limits.")

XV_ROUTE_DESCRIPTION("/process/credentials_set_mask",
  "更新掩码并保留低 9 个权限位，返回旧的文件创建掩码。",
  "Replace the current group's file creation mask and return its old value.")

XV_ROUTE_DESCRIPTION("/process/credentials_set_uid",
  "按权限修改有效 UID。root 在 effective_only 为 false 时还会修改真实和保存 UID。成功返回 0，无权限或 ID 无效返回 -1。",
  "Set the current group's effective UID and optionally real and saved UIDs. Returns zero or -1.")

XV_ROUTE_DESCRIPTION("/process/credentials_snapshot",
  "返回当前任务的凭据值快照。无用户进程资源时返回默认凭据。",
  "Return a synchronized credential value snapshot, or default credentials without a current user task.")

XV_ROUTE_DESCRIPTION("/process/current_address_space",
  "借用当前用户任务的地址空间。调用前必须确认用户地址空间存在。",
  "Borrow the current task's address space. Requires a running task with a user address space.")

XV_ROUTE_DESCRIPTION("/process/current_address_space_if_running",
  "借用当前任务的用户地址空间。空闲 hart 或纯内核任务返回空指针。",
  "Borrow the current task's user address space, or return nullptr on an idle hart or in a kernel-only task.")

XV_ROUTE_DESCRIPTION("/process/current_cpu_identity",
  "返回同步服务用于标识当前 hart 的不透明标识。",
  "Return the synchronization service's opaque identity for the calling hart.")

XV_ROUTE_DESCRIPTION("/process/current_cpu_lock_depth",
  "返回同步服务记录的本地关中断嵌套深度。",
  "Return the local interrupt-disable nesting depth tracked by the synchronization service.")

XV_ROUTE_DESCRIPTION("/process/current_filesystem_worker",
  "检查当前任务的文件系统工作线程标记。空闲时返回 false。",
  "Return whether the current task was marked as a filesystem worker. An idle hart returns false.")

XV_ROUTE_DESCRIPTION("/process/current_kernel_stack",
  "返回当前任务的内核栈基址。空闲时返回 0。",
  "Return the current task's kernel stack base, or zero on an idle hart.")

XV_ROUTE_DESCRIPTION("/process/current_task",
  "返回当前 hart 正在运行的进程或内核任务。",
  "Return the process or kernel task currently running on this hart.")

XV_ROUTE_DESCRIPTION("/process/deliver_signals",
  "在返回用户态前处理当前任务的停止、继续、终止和用户信号处理器。",
  "Process pending stop, continue, termination and handler delivery for the current task before it returns to user mode.")

XV_ROUTE_DESCRIPTION("/process/detach_terminal",
  "移除仍指向该终端的会话关联。",
  "Drop session associations for the supplied terminal identity.")

XV_ROUTE_DESCRIPTION("/process/dump",
  "将已登记的进程描述符状态打印到诊断输出。",
  "Print diagnostic information about registered process descriptors.")

XV_ROUTE_DESCRIPTION("/process/enter_user_mappings",
  "返回用户态前刷新并发布本 hart 使用的映射版本。最后一次版本检查在关中断状态下执行。",
  "Publish the local user translation epoch before returning through the trampoline.")

XV_ROUTE_DESCRIPTION("/process/execute",
  "用当前进程与指定路径、参数及环境调用装载器。成功返回参数个数，失败返回负值。",
  "Load a filesystem executable into the current task using kernel-owned path, argument and environment buffers.")

XV_ROUTE_DESCRIPTION("/process/execution_dispatch",
  "按调度器选中的任务执行一次上下文切换。",
  "Dispatch the task selected by the scheduler by switching execution context.")

XV_ROUTE_DESCRIPTION("/process/exit_process",
  "请求整个线程组退出，记录普通退出状态。该接口不返回。",
  "Request thread-group exit with a plain status. This call never returns.")

XV_ROUTE_DESCRIPTION("/process/exit_thread",
  "结束当前线程并保存 join 结果。最后一个活线程完成进程退出。",
  "Terminate the current thread with a join result. The last live thread completes process exit.")

XV_ROUTE_DESCRIPTION("/process/external_irq_account",
  "为当前 hart 的外部中断处理更新计数。",
  "Update external interrupt accounting for the current hart.")

XV_ROUTE_DESCRIPTION("/process/file_context",
  "借用当前用户线程组共享的文件系统上下文。引用随该上下文失效。",
  "Borrow the filesystem context shared by the current thread group. Requires a running user task.")

XV_ROUTE_DESCRIPTION("/process/fork_process",
  "复制调用方的地址空间、文件上下文和进程状态。父进程得到子 PID，子进程得到 0，失败返回负值。",
  "Clone the caller's address space, file context and process state. Returns the child's PID to the parent or a negative value on failure. The child resumes with zero.")

XV_ROUTE_DESCRIPTION("/process/get_process_group",
  "返回当前进程的进程组 ID。",
  "Return the process group of the current process.")

XV_ROUTE_DESCRIPTION("/process/get_session",
  "返回进程所属会话的 ID。PID 为 0 表示查询调用方，找不到会话时返回 -1。",
  "Return the session identifier for the selected process. Zero PID selects self.")

XV_ROUTE_DESCRIPTION("/process/has_current_task",
  "判断当前 hart 是否正在运行用户线程或内核任务。",
  "Return whether the calling hart is executing a process or a kernel task.")

XV_ROUTE_DESCRIPTION("/process/initialize",
  "初始化进程对象存储、等待管理和其他进程状态。",
  "Initialize process storage, wait management, and other process service state.")

XV_ROUTE_DESCRIPTION("/process/inspect_exec",
  "按检查者权限复制目标进程的指定执行快照字段。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。",
  "Copy a selected executable snapshot field for the target PID, subject to inspector permissions. Returns whether the snapshot was copied.")

XV_ROUTE_DESCRIPTION("/process/inspect_files",
  "按检查者权限遍历目标进程的打开文件摘要。传入空回调时只统计数量。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。",
  "Visit open-file summaries for the target PID, subject to inspector permissions. Returns the descriptor count or a negative error. A null visitor only counts entries.")

XV_ROUTE_DESCRIPTION("/process/interrupted",
  "查询任务是否有使当前可中断操作结束的状态。",
  "Check whether the task has a pending interruption for an interruptible operation.")

XV_ROUTE_DESCRIPTION("/process/join_thread",
  "等待同组线程退出，可把结果写到用户地址。成功返回 0，失败返回负 errno。状态写回失败时仍可重试 join。",
  "Join a sibling and optionally write its result to a caller user address. Returns zero or a negative errno value. A failed copy leaves the target joinable.")

XV_ROUTE_DESCRIPTION("/process/kill",
  "对指定用户进程发出传统终止请求。成功返回 0，无法终止目标时返回 -1。",
  "Request termination of the identified user process using the legacy kill operation. Returns zero on success or -1 if no target can be killed.")

XV_ROUTE_DESCRIPTION("/process/leave_user_mappings",
  "在用户陷阱入口标记本 hart 已离开用户映射，并通知映射版本等待者。应在重新开中断前调用。",
  "Leave the local user translation epoch on entry from user mode.")

XV_ROUTE_DESCRIPTION("/process/load_current_executable",
  "从调用方持有的内存缓冲区装载程序。路径用于记录映像名，参数和环境向量以空指针结束。成功返回参数个数，失败返回负值。",
  "Replace the current image from a borrowed memory buffer. The path names the image for diagnostics. Argument and environment vectors are null-terminated. Returns the new argument count or a negative error.")

XV_ROUTE_DESCRIPTION("/process/may_read_terminal",
  "按前台作业控制规则判断当前任务能否读取该终端。",
  "Check whether the calling task can read the supplied terminal under the job-control rules.")

XV_ROUTE_DESCRIPTION("/process/next_process_deadline",
  "查询进程侧等待的下一项截止时间。",
  "Query the next deadline for a process-side wait.")

XV_ROUTE_DESCRIPTION("/process/pin_controlling_terminal",
  "固定调用方控制终端的生命周期。成功后通过设备服务释放引用。无终端或固定失败时返回空指针。",
  "Acquire a lifetime pin on the caller's controlling terminal. Returns nullptr without a terminal or when it cannot be pinned. Release a successful pin through the device service.")

XV_ROUTE_DESCRIPTION("/process/pin_current_file",
  "为本次系统调用借用 FD 对应的文件。固定引用可跨并发 close 或 FD 复用，失败返回空指针。",
  "Borrow the open file behind a descriptor until syscall cleanup, or return nullptr. The pin survives concurrent close or descriptor reuse.")

XV_ROUTE_DESCRIPTION("/process/poll_close",
  "释放轮询等待及其已经登记的通道。",
  "Release a poll wait and the channels it registered.")

XV_ROUTE_DESCRIPTION("/process/poll_deadline",
  "为轮询等待设置超时截止值。",
  "Set the timeout deadline for a poll wait.")

XV_ROUTE_DESCRIPTION("/process/poll_failed",
  "检查轮询等待登记是否发生失败。",
  "Check whether the poll wait failed to register its interests.")

XV_ROUTE_DESCRIPTION("/process/poll_open",
  "为当前任务分配一次轮询等待的句柄。",
  "Allocate a handle for a poll wait on the current task.")

XV_ROUTE_DESCRIPTION("/process/poll_sleep",
  "使任务等待已登记通道的变化，可选择中断行为。",
  "Sleep on the registered poll channels with the requested interruption behavior.")

XV_ROUTE_DESCRIPTION("/process/poll_watch",
  "为指定轮询等待登记一个可唤醒的事件通道。",
  "Register a channel that can wake the specified poll wait.")

XV_ROUTE_DESCRIPTION("/process/post_terminal_interrupt",
  "向终端前台进程组投递信号，后续处理由延迟通知路径完成。",
  "Post a signal to the terminal's foreground group for deferred delivery processing.")

XV_ROUTE_DESCRIPTION("/process/prepare_interruptible_sleep",
  "在持有条件锁时登记可被信号打断的等待。睡眠前释放条件锁。",
  "Register an interruptible wait under the caller's condition lock. Release the lock before calling sleep().")

XV_ROUTE_DESCRIPTION("/process/prepare_sleep",
  "在持有外部条件锁时将当前任务登记到等待通道。先释放条件锁，再调用 sleep。",
  "Register the current task on a channel while the caller still holds the condition lock. Release that lock before calling sleep().")

XV_ROUTE_DESCRIPTION("/process/prepare_user_return",
  "为返回用户态准备进程状态和相关映射。",
  "Prepare process state and mappings for a return to user mode.")

XV_ROUTE_DESCRIPTION("/process/reclaim_inactive_mappings",
  "请求内存服务回收非活动进程映射，返回累计回收页数。",
  "Ask memory to reclaim inactive mappings from registered process address spaces. Returns the accumulated number of pages reclaimed.")

XV_ROUTE_DESCRIPTION("/process/restart_syscall",
  "把陷阱帧恢复到可重新发起系统调用的状态。",
  "Restore the trap frame so the system call can be retried.")

XV_ROUTE_DESCRIPTION("/process/running_thread_id",
  "返回当前任务的执行标识。空闲时返回 0，内核任务使用负标识。",
  "Return the current task identifier, or zero on an idle hart. Kernel tasks use negative identifiers.")

XV_ROUTE_DESCRIPTION("/process/send_signal",
  "向进程或进程组发送标准信号。正值指 PID，0 指本组，小于 -1 指指定组。信号号为 0 时只检查目标和权限。",
  "Send a standard signal to the selected process or group. Signal zero checks existence and permission without delivering a signal.")

XV_ROUTE_DESCRIPTION("/process/set_process_group",
  "在会话、亲子关系与 exec 约束下修改进程组。PID 为 0 表示自身，组为 0 表示目标 PID。",
  "Move the selected process into a process group subject to session and parent rules. Zero PID selects self and zero group selects the target PID.")

XV_ROUTE_DESCRIPTION("/process/set_signal_disposition",
  "更新当前进程的传统默认或忽略动作。返回旧动作，参数不受支持时返回 -1。",
  "Set the legacy default or ignore action on the current process. Returns the previous disposition or -1.")

XV_ROUTE_DESCRIPTION("/process/set_terminal_foreground",
  "为控制终端设置前台进程组。目标组必须属于同一会话。",
  "Assign a process group in the caller's session to the controlling terminal. Returns zero or a negative error.")

XV_ROUTE_DESCRIPTION("/process/set_user_pc",
  "设置当前任务返回用户态时使用的指令地址。",
  "Set the instruction address used when the current task returns to user mode.")

XV_ROUTE_DESCRIPTION("/process/signal_thread",
  "向同组线程发送信号。成功返回 0，失败返回负 errno。",
  "Send a signal to the caller or another live thread in its group. Returns zero or a negative errno value.")

XV_ROUTE_DESCRIPTION("/process/signals",
  "处理当前任务等待交付的信号。",
  "Process signals pending for the current task.")

XV_ROUTE_DESCRIPTION("/process/sleep",
  "当先前登记仍有效时挂起任务。登记后先到达的唤醒会取消本次睡眠。",
  "Commit the prepared wait if it is still pending. A wakeup between prepare and sleep cancels it.")

XV_ROUTE_DESCRIPTION("/process/snapshot_after",
  "复制游标之后 PID 最小的进程快照。枚举结束时返回 false。",
  "Copy the next process snapshot with PID greater than the cursor. Returns false at the end of the scan.")

XV_ROUTE_DESCRIPTION("/process/snapshot_thread_after",
  "复制游标之后 TID 最小的线程快照。非零 PID 限定线程组。枚举结束时返回 false。",
  "Copy the next thread snapshot after the TID cursor, filtered by PID when requested. Returns false at the end of the scan.")

XV_ROUTE_DESCRIPTION("/process/synchronize_file_mappings",
  "文件后端先发布变化，随后推进映射版本并等待使用旧版本的 hart 离开。调用点必须允许等待。",
  "Wait for harts still using a superseded translation epoch after a file mapping change.")

XV_ROUTE_DESCRIPTION("/process/syscall_arguments",
  "从当前任务陷阱帧中读取系统调用参数。",
  "Read system-call arguments from the current task's trap frame.")

XV_ROUTE_DESCRIPTION("/process/syscall_result",
  "把系统调用返回值写入当前任务的陷阱帧。",
  "Write the system-call result into the current task's trap frame.")

XV_ROUTE_DESCRIPTION("/process/system_statistics",
  "取得全局任务切换与用户任务创建计数的值快照。",
  "Snapshot the system-wide dispatch and process creation counters.")

XV_ROUTE_DESCRIPTION("/process/task_begin_system_call",
  "在分派系统调用之前清除该次调用的信号中断标记。",
  "Reset signal restart bookkeeping before dispatching the current syscall.")

XV_ROUTE_DESCRIPTION("/process/task_debug_name",
  "借用描述符内部的有界任务名称。应在描述符失效前完成复制。",
  "Borrow the current task's debug name. The caller must copy it before the task lifetime ends.")

XV_ROUTE_DESCRIPTION("/process/task_finish_system_call",
  "释放本次调用固定的文件引用，根据标志、信号和返回值处理继续、重启或中断。重启路径恢复首个参数寄存器。",
  "Resolve the current syscall result, including signal interruption and restart when the syscall flags allow it.")

XV_ROUTE_DESCRIPTION("/process/task_id",
  "返回线程组共享的用户 PID。纯内核任务没有用户 PID。",
  "Return the user PID of the current execution context. Requires a current task.")

XV_ROUTE_DESCRIPTION("/process/task_is_killed",
  "检查当前操作是否应因信号、传统 kill、其他线程 exec 或组退出而结束。发现用户处理器时会标记当前系统调用已中断。",
  "Check whether the current task should stop its current operation for signals, legacy kill, exec or group exit.")

XV_ROUTE_DESCRIPTION("/process/task_kernel_stack",
  "返回描述符内核栈的基址。",
  "Return the kernel stack base of the current task. Requires a current task.")

XV_ROUTE_DESCRIPTION("/process/task_mark_filesystem_worker",
  "标记当前执行上下文为文件系统工作线程，供文件系统路由判断。",
  "Mark the current task as a filesystem worker.")

XV_ROUTE_DESCRIPTION("/process/task_pin_cpu",
  "将当前任务限制在指定 hart。索引不合法时返回 -1。",
  "Set scheduler affinity for the current task using a valid hart index. Returns zero or -1.")

XV_ROUTE_DESCRIPTION("/process/task_request_kill",
  "设置描述符的传统 kill 标记。",
  "Set the current task's legacy kill flag.")

XV_ROUTE_DESCRIPTION("/process/task_signal_action",
  "使用可选用户缓冲区读取或安装信号动作。restorer 是用户返回跳板，成功返回 0，验证或复制失败返回 -1。",
  "Query or update the current process's user signal action using caller user addresses.")

XV_ROUTE_DESCRIPTION("/process/task_signal_mask",
  "修改当前线程的信号掩码并可写回旧值。对应用户地址为 0 时跳过该项复制。",
  "Read or update the current thread's signal mask using caller user addresses.")

XV_ROUTE_DESCRIPTION("/process/task_signal_pending",
  "向指定用户地址写入已阻塞、尚待处理的信号掩码。",
  "Copy the blocked pending signal mask to a caller user address.")

XV_ROUTE_DESCRIPTION("/process/task_signal_return",
  "验证用户信号帧并恢复用户寄存器。成功返回帧中保存的返回寄存器值。",
  "Validate the signal frame and restore the current task's saved user registers.")

XV_ROUTE_DESCRIPTION("/process/task_signal_suspend",
  "从用户地址临时安装掩码并等待。被已捕获信号中断时返回 -EINTR，其余失败或终止情形返回 -1。",
  "Temporarily replace the current thread's mask and suspend it for signal delivery.")

XV_ROUTE_DESCRIPTION("/process/task_stop_requested",
  "判断当前线程是否有适用的作业控制停止信号。检查过程可能领取组信号。",
  "Check for a job-control stop applicable to the current task.")

XV_ROUTE_DESCRIPTION("/process/task_termination_status",
  "返回普通终止状态，可通过可选内核输出指针取得选中的终止信号。",
  "Read the plain termination status and optionally write the selected signal through a kernel pointer.")

XV_ROUTE_DESCRIPTION("/process/task_thread_id",
  "返回描述符的执行标识。用户线程用正 TID，内核任务用负标识。",
  "Return the execution identifier of the current task. Requires a current task.")

XV_ROUTE_DESCRIPTION("/process/task_trap_frame_address",
  "返回分配给此线程的陷阱帧用户虚拟地址。",
  "Return the caller's user virtual trap frame address.")

XV_ROUTE_DESCRIPTION("/process/terminal_foreground",
  "查询调用方控制终端的前台进程组。终端不匹配时返回负值。",
  "Return the foreground process group for the caller's controlling terminal, or a negative error.")

XV_ROUTE_DESCRIPTION("/process/timer",
  "转交定时节拍给进程管理，以处理超时和当前任务调度。",
  "Forward a timer tick to process management for timeout and scheduling work.")

XV_ROUTE_DESCRIPTION("/process/timer_account",
  "记录一次本地定时节拍对应的进程运行统计。",
  "Account for process execution on a local timer tick.")

XV_ROUTE_DESCRIPTION("/process/vm_synchronize",
  "同步正在运行的线程对指定地址空间映射变化的观察。",
  "Synchronize running threads with changes in the given address space.")

XV_ROUTE_DESCRIPTION("/process/vm_wake",
  "唤醒等待指定地址空间映射状态变化的任务。",
  "Wake tasks waiting for mapping changes in the given address space.")

XV_ROUTE_DESCRIPTION("/process/wait",
  "回收任意已退出的子进程。状态地址非零时写入普通退出状态。成功返回子 PID，失败返回 -1。",
  "Reap a child and optionally write its plain exit status to a caller user address. Returns the child PID or -1.")

XV_ROUTE_DESCRIPTION("/process/wait_for_child",
  "按 PID 或进程组选取子进程事件。-1 代表任意子进程，0 代表本组，小于 -1 代表指定组。状态地址为 0 时丢弃编码状态。无事件的非阻塞等待返回 0，失败返回 -1。",
  "Wait for a selected child event and optionally write POSIX-style encoded status. Returns the PID, zero for a nonblocking wait without an event, or -1.")

XV_ROUTE_DESCRIPTION("/process/wait_for_generation",
  "先订阅变化，再与已观察值比较。期限是绝对单调毫秒，~0UL 表示无期限。返回后重新检查代数。",
  "Subscribe to generation changes before comparing with the observed value. Use an absolute monotonic millisecond deadline or ~0UL for no deadline. Recheck the generation on return.")

XV_ROUTE_DESCRIPTION("/process/wait_locked_until",
  "先订阅通道再释放调用方已持有的锁。唤醒、中断或绝对毫秒期限到达后重新取得锁。返回后重新检查条件。",
  "Watch a channel before releasing the caller's held lock. Return with that lock reacquired after wakeup, interruption or the absolute monotonic millisecond deadline. Recheck the condition on return.")

XV_ROUTE_DESCRIPTION("/process/wait_word",
  "当对齐的用户字仍等于预期值时登记组内等待。期限是绝对单调毫秒，0 表示无限期。字值不符、访问失败、中断、超时或资源不足会返回对应负 errno。返回后重新检查字值。",
  "Wait in the caller's thread group while an aligned user word equals the expected value. The deadline is absolute monotonic milliseconds, with zero meaning no timeout.")

XV_ROUTE_DESCRIPTION("/process/wake_word",
  "唤醒当前线程组内该对齐用户字上的等待者，最多唤醒指定数量。返回实际唤醒数，参数无效时返回负 errno。",
  "Wake up to the requested number of waiters on an aligned user word in the caller's thread group. Returns the number woken or a negative errno value.")

XV_ROUTE_DESCRIPTION("/process/wakeup",
  "唤醒通道上的普通等待者，并通知该通道的 poll 订阅。",
  "Wake tasks waiting on the channel and notify its polling subscriptions.")

XV_ROUTE_DESCRIPTION("/process/wakeup_one",
  "最多唤醒一个普通等待者，同时通知该通道上的 poll 订阅。",
  "Wake at most one sleeping task on the channel and notify its polling subscriptions.")

XV_ROUTE_DESCRIPTION("/process/yield",
  "主动放弃当前任务的 CPU 时间片，让调度器重新选取任务。",
  "Yield the current task's CPU slice so the scheduler can choose another task.")
