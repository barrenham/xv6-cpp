# 进程服务 API

[English](api.en.md)

## 边界接口

### `boundary/api.cppm`

<a id="process-initialize-21785abef"></a>
#### `xv::process::initialize`

[源码](../../../kernel/services/process/boundary/api.cppm#L12)

```doxygen
@fn void xv::process::initialize()
@brief 在启动时初始化所属的注册表、锁与运行状态，然后接好所需请求。在首次使用前调用一次。
```

<a id="process-create-initial-process-432cacb12"></a>
#### `xv::process::create_initial_process`

[源码](../../../kernel/services/process/boundary/api.cppm#L13)

```doxygen
@fn void xv::process::create_initial_process()
@brief 建立初始用户进程并交给调度器。要求启动阶段已经完成管理器初始化。
```

<a id="process-fork-process-a3bd38bcb"></a>
#### `xv::process::fork_process`

[源码](../../../kernel/services/process/boundary/api.cppm#L14)

```doxygen
@fn int xv::process::fork_process()
@brief 复制调用方的地址空间、文件上下文和进程状态。父进程得到子 PID，子进程得到 0，失败返回负值。
```

<a id="process-current-address-space-c75aae849"></a>
#### `xv::process::current_address_space`

[源码](../../../kernel/services/process/boundary/api.cppm#L15)

```doxygen
@fn AddressSpace &xv::process::current_address_space()
@brief 借用当前用户任务的地址空间。调用前必须确认用户地址空间存在。
```

<a id="process-current-address-space-if-running-19150d79e"></a>
#### `xv::process::current_address_space_if_running`

[源码](../../../kernel/services/process/boundary/api.cppm#L16)

```doxygen
@fn AddressSpace *xv::process::current_address_space_if_running()
@brief 借用当前任务的用户地址空间。空闲 hart 或纯内核任务返回空指针。
```

<a id="process-has-current-task-27425abd3"></a>
#### `xv::process::has_current_task`

[源码](../../../kernel/services/process/boundary/api.cppm#L17)

```doxygen
@fn bool xv::process::has_current_task()
@brief 判断当前 hart 是否正在运行用户线程或内核任务。
```

<a id="process-running-thread-id-1939257b1"></a>
#### `xv::process::running_thread_id`

[源码](../../../kernel/services/process/boundary/api.cppm#L18)

```doxygen
@fn int xv::process::running_thread_id()
@brief 返回当前任务的执行标识。空闲时返回 0，内核任务使用负标识。
```

<a id="process-current-filesystem-worker-1767151dd"></a>
#### `xv::process::current_filesystem_worker`

[源码](../../../kernel/services/process/boundary/api.cppm#L19)

```doxygen
@fn bool xv::process::current_filesystem_worker()
@brief 检查当前任务的文件系统工作线程标记。空闲时返回 false。
```

<a id="process-current-kernel-stack-3205536bf"></a>
#### `xv::process::current_kernel_stack`

[源码](../../../kernel/services/process/boundary/api.cppm#L20)

```doxygen
@fn unsigned long xv::process::current_kernel_stack()
@brief 返回当前任务的内核栈基址。空闲时返回 0。
```

<a id="process-current-cpu-lock-depth-260600125"></a>
#### `xv::process::current_cpu_lock_depth`

[源码](../../../kernel/services/process/boundary/api.cppm#L21)

```doxygen
@fn unsigned xv::process::current_cpu_lock_depth()
@brief 返回同步服务记录的本地关中断嵌套深度。
```

<a id="process-current-cpu-identity-d129fc534"></a>
#### `xv::process::current_cpu_identity`

[源码](../../../kernel/services/process/boundary/api.cppm#L22)

```doxygen
@fn void *xv::process::current_cpu_identity()
@brief 返回同步服务用于标识当前 hart 的不透明标识。
```

<a id="process-load-current-executable-38d5c2d54"></a>
#### `xv::process::load_current_executable`

[源码](../../../kernel/services/process/boundary/api.cppm#L23)

```doxygen
@fn int xv::process::load_current_executable(const void *, unsigned long, const char *, char *const *, char *const *)
@brief 从调用方持有的内存缓冲区装载程序。路径用于记录映像名，参数和环境向量以空指针结束。成功返回参数个数，失败返回负值。
```

<a id="process-file-context-f884f06c5"></a>
#### `xv::process::file_context`

[源码](../../../kernel/services/process/boundary/api.cppm#L25)

```doxygen
@fn xv::fs::ProcessFiles &xv::process::file_context()
@brief 借用当前用户线程组共享的文件系统上下文。引用随该上下文失效。
```

<a id="process-pin-current-file-6549ffb3b"></a>
#### `xv::process::pin_current_file`

[源码](../../../kernel/services/process/boundary/api.cppm#L26)

```doxygen
@fn xv::fs::File *xv::process::pin_current_file(int descriptor)
@brief 为本次系统调用借用 FD 对应的文件。固定引用可跨并发 close 或 FD 复用，失败返回空指针。
```

<a id="process-create-thread-09e6fa270"></a>
#### `xv::process::create_thread`

[源码](../../../kernel/services/process/boundary/api.cppm#L27)

```doxygen
@fn long xv::process::create_thread(unsigned long entry, unsigned long argument, unsigned long stack, unsigned long tls)
@brief 在线程组内建立执行上下文。入口是用户指令地址，栈顶须 16 字节对齐，TLS 用于初始化线程指针。成功返回正 TID，失败返回负 errno。
@param entry 用户态入口地址。
@param argument 新线程的首个参数。
@param stack 16 字节对齐的用户栈顶。
@param tls 初始线程指针。
```

<a id="process-join-thread-173ca43ce"></a>
#### `xv::process::join_thread`

[源码](../../../kernel/services/process/boundary/api.cppm#L29)

```doxygen
@fn int xv::process::join_thread(int tid, unsigned long result)
@brief 等待同组线程退出，可把结果写到用户地址。成功返回 0，失败返回负 errno。状态写回失败时仍可重试 join。
```

<a id="process-signal-thread-92b9cee94"></a>
#### `xv::process::signal_thread`

[源码](../../../kernel/services/process/boundary/api.cppm#L30)

```doxygen
@fn int xv::process::signal_thread(int tid, int signal)
@brief 向同组线程发送信号。成功返回 0，失败返回负 errno。
```

<a id="process-wait-word-737f77e01"></a>
#### `xv::process::wait_word`

[源码](../../../kernel/services/process/boundary/api.cppm#L31)

```doxygen
@fn int xv::process::wait_word(unsigned long address, unsigned expected, unsigned long deadline = 0)
@brief 当对齐的用户字仍等于预期值时登记组内等待。期限是绝对单调毫秒，0 表示无限期。字值不符、访问失败、中断、超时或资源不足会返回对应负 errno。返回后重新检查字值。
@param address 等待的用户字地址。
@param expected 开始等待时仍须匹配的字值。
@param deadline 绝对单调毫秒期限，0 表示无期限。
@retval -EAGAIN 登记时字值已改变。
@retval -EFAULT 无法读取该用户字。
@retval -EINTR 等待线程被终止。
@retval -ETIMEDOUT 期限内未收到匹配唤醒。
@retval -ENOMEM 无法建立等待订阅。
@return 其余情况返回 0，调用方需重新检查用户字。
```

<a id="process-wake-word-84b394d11"></a>
#### `xv::process::wake_word`

[源码](../../../kernel/services/process/boundary/api.cppm#L32)

```doxygen
@fn int xv::process::wake_word(unsigned long address, unsigned count)
@brief 唤醒当前线程组内该对齐用户字上的等待者，最多唤醒指定数量。返回实际唤醒数，参数无效时返回负 errno。
```

<a id="process-exit-thread-aa28774d6"></a>
#### `xv::process::exit_thread`

[源码](../../../kernel/services/process/boundary/api.cppm#L34)

```doxygen
@fn void xv::process::exit_thread(unsigned long result)
@brief 结束当前线程并保存 join 结果。最后一个活线程完成进程退出。
```

<a id="process-exit-process-bcb758a76"></a>
#### `xv::process::exit_process`

[源码](../../../kernel/services/process/boundary/api.cppm#L35)

```doxygen
@fn void xv::process::exit_process(int status)
@brief 请求整个线程组退出，记录普通退出状态。该接口不返回。
```

<a id="process-wait-da6e5275b"></a>
#### `xv::process::wait`

[源码](../../../kernel/services/process/boundary/api.cppm#L36)

```doxygen
@fn int xv::process::wait(unsigned long status_address)
@brief 回收任意已退出的子进程。状态地址非零时写入普通退出状态。成功返回子 PID，失败返回 -1。
```

<a id="process-wait-for-child-4dc9c1471"></a>
#### `xv::process::wait_for_child`

[源码](../../../kernel/services/process/boundary/api.cppm#L37)

```doxygen
@fn int xv::process::wait_for_child(int pid, unsigned long status_address, int options)
@brief 按 PID 或进程组选取子进程事件。-1 代表任意子进程，0 代表本组，小于 -1 代表指定组。状态地址为 0 时丢弃编码状态。无事件的非阻塞等待返回 0，失败返回 -1。
@param pid 子进程或组选择器。
@param status_address 可选用户状态写回地址。
@param options WNOHANG、WUNTRACED、WCONTINUED 的组合。
```

<a id="process-kill-27d312fa3"></a>
#### `xv::process::kill`

[源码](../../../kernel/services/process/boundary/api.cppm#L38)

```doxygen
@fn int xv::process::kill(int pid)
@brief 对指定用户进程发出传统终止请求。成功返回 0，无法终止目标时返回 -1。
```

<a id="process-send-signal-598c33bcd"></a>
#### `xv::process::send_signal`

[源码](../../../kernel/services/process/boundary/api.cppm#L39)

```doxygen
@fn int xv::process::send_signal(int target, int signal)
@brief 向进程或进程组发送标准信号。正值指 PID，0 指本组，小于 -1 指指定组。信号号为 0 时只检查目标和权限。
@return 成功返回 0，目标、权限或信号存在问题时返回 -1。
```

<a id="process-deliver-signals-0c1583f18"></a>
#### `xv::process::deliver_signals`

[源码](../../../kernel/services/process/boundary/api.cppm#L40)

```doxygen
@fn void xv::process::deliver_signals()
@brief 在返回用户态前处理当前任务的停止、继续、终止和用户信号处理器。
```

<a id="process-set-signal-disposition-d4e16694f"></a>
#### `xv::process::set_signal_disposition`

[源码](../../../kernel/services/process/boundary/api.cppm#L41)

```doxygen
@fn int xv::process::set_signal_disposition(int signal, int action)
@brief 更新当前进程的传统默认或忽略动作。返回旧动作，参数不受支持时返回 -1。
```

<a id="process-post-terminal-interrupt-ca0e41eb8"></a>
#### `xv::process::post_terminal_interrupt`

[源码](../../../kernel/services/process/boundary/api.cppm#L42)

```doxygen
@fn void xv::process::post_terminal_interrupt(void *terminal, int signal)
@brief 向终端前台进程组投递信号，后续处理由延迟通知路径完成。
```

<a id="process-service-signal-notifications-ec55475b3"></a>
#### `xv::process::service_signal_notifications`

[源码](../../../kernel/services/process/boundary/api.cppm#L43)

```doxygen
@fn void xv::process::service_signal_notifications()
@brief 在可以取得所需进程锁的位置处理延迟信号和子进程通知。
```

<a id="process-pin-controlling-terminal-aaf675d0d"></a>
#### `xv::process::pin_controlling_terminal`

[源码](../../../kernel/services/process/boundary/api.cppm#L44)

```doxygen
@fn void *xv::process::pin_controlling_terminal()
@brief 固定调用方控制终端的生命周期。成功后通过设备服务释放引用。无终端或固定失败时返回空指针。
```

<a id="process-claim-terminal-863047b30"></a>
#### `xv::process::claim_terminal`

[源码](../../../kernel/services/process/boundary/api.cppm#L45)

```doxygen
@fn int xv::process::claim_terminal(void *terminal)
@brief 按会话权限规则关联控制终端。成功返回 0，失败返回负值。
```

<a id="process-detach-terminal-21105d05c"></a>
#### `xv::process::detach_terminal`

[源码](../../../kernel/services/process/boundary/api.cppm#L46)

```doxygen
@fn void xv::process::detach_terminal(void *terminal)
@brief 移除仍指向该终端的会话关联。
```

<a id="process-terminal-foreground-8cb74b1db"></a>
#### `xv::process::terminal_foreground`

[源码](../../../kernel/services/process/boundary/api.cppm#L47)

```doxygen
@fn int xv::process::terminal_foreground(void *terminal)
@brief 查询调用方控制终端的前台进程组。终端不匹配时返回负值。
```

<a id="process-set-terminal-foreground-cdef4ddee"></a>
#### `xv::process::set_terminal_foreground`

[源码](../../../kernel/services/process/boundary/api.cppm#L48)

```doxygen
@fn int xv::process::set_terminal_foreground(void *terminal, int group)
@brief 为控制终端设置前台进程组。目标组必须属于同一会话。
```

<a id="process-may-read-terminal-8ab9bbb7d"></a>
#### `xv::process::may_read_terminal`

[源码](../../../kernel/services/process/boundary/api.cppm#L49)

```doxygen
@fn bool xv::process::may_read_terminal(void *terminal)
@brief 按前台作业控制规则判断当前任务能否读取该终端。
```

<a id="process-get-process-group-e235a26be"></a>
#### `xv::process::get_process_group`

[源码](../../../kernel/services/process/boundary/api.cppm#L50)

```doxygen
@fn int xv::process::get_process_group()
@brief 返回当前进程的进程组 ID。
```

<a id="process-set-process-group-d386ec86c"></a>
#### `xv::process::set_process_group`

[源码](../../../kernel/services/process/boundary/api.cppm#L51)

```doxygen
@fn int xv::process::set_process_group(int pid, int group)
@brief 在会话、亲子关系与 exec 约束下修改进程组。PID 为 0 表示自身，组为 0 表示目标 PID。
```

<a id="process-get-session-0af9387a2"></a>
#### `xv::process::get_session`

[源码](../../../kernel/services/process/boundary/api.cppm#L52)

```doxygen
@fn int xv::process::get_session(int pid)
@brief 返回进程所属会话的 ID。PID 为 0 表示查询调用方，找不到会话时返回 -1。
```

<a id="process-create-session-11d26efee"></a>
#### `xv::process::create_session`

[源码](../../../kernel/services/process/boundary/api.cppm#L53)

```doxygen
@fn int xv::process::create_session()
@brief 为符合条件的调用方建立会话及进程组。成功返回新会话 ID，失败返回 -1。
```

<a id="process-reclaim-inactive-mappings-8c04edfca"></a>
#### `xv::process::reclaim_inactive_mappings`

[源码](../../../kernel/services/process/boundary/api.cppm#L54)

```doxygen
@fn unsigned xv::process::reclaim_inactive_mappings()
@brief 请求内存服务回收非活动进程映射，返回累计回收页数。
```

<a id="process-prepare-sleep-00116841e"></a>
#### `xv::process::prepare_sleep`

[源码](../../../kernel/services/process/boundary/api.cppm#L55)

```doxygen
@fn void xv::process::prepare_sleep(void *channel)
@brief 在持有外部条件锁时将当前任务登记到等待通道。先释放条件锁，再调用 sleep。
```

<a id="process-prepare-interruptible-sleep-38d8e3976"></a>
#### `xv::process::prepare_interruptible_sleep`

[源码](../../../kernel/services/process/boundary/api.cppm#L56)

```doxygen
@fn void xv::process::prepare_interruptible_sleep(void *channel)
@brief 在持有条件锁时登记可被信号打断的等待。睡眠前释放条件锁。
```

<a id="process-sleep-705362d5e"></a>
#### `xv::process::sleep`

[源码](../../../kernel/services/process/boundary/api.cppm#L57)

```doxygen
@fn void xv::process::sleep()
@brief 当先前登记仍有效时挂起任务。登记后先到达的唤醒会取消本次睡眠。
```

<a id="process-wakeup-2a15c8d5a"></a>
#### `xv::process::wakeup`

[源码](../../../kernel/services/process/boundary/api.cppm#L58)

```doxygen
@fn void xv::process::wakeup(void *channel)
@brief 唤醒通道上的普通等待者，并通知该通道的 poll 订阅。
@details 普通等待任务与 poll 订阅共用同一个通道键。
```

<a id="process-wakeup-one-2eb706af6"></a>
#### `xv::process::wakeup_one`

[源码](../../../kernel/services/process/boundary/api.cppm#L59)

```doxygen
@fn void xv::process::wakeup_one(void *channel)
@brief 最多唤醒一个普通等待者，同时通知该通道上的 poll 订阅。
```

<a id="process-make-poll-wait-3cf3acff6"></a>
#### `xv::process::make_poll_wait`

[源码](../../../kernel/services/process/boundary/api.cppm#L60)

```doxygen
@fn PollWait xv::process::make_poll_wait()
@brief 为当前任务创建作用域内的 poll 等待。退出作用域会取消订阅和期限。
```

<a id="process-wire-poll-routes-0d2110aa0"></a>
#### `xv::process::wire_poll_routes`

[源码](../../../kernel/services/process/boundary/api.cppm#L61)

```doxygen
@fn void xv::process::wire_poll_routes()
@brief 在启动装配阶段绑定 poll 句柄的创建、使用与关闭请求。
```

<a id="process-wait-locked-until-e6f3be585"></a>
#### `xv::process::wait_locked_until`

[源码](../../../kernel/services/process/boundary/api.cppm#L62)

```doxygen
@fn void xv::process::wait_locked_until(void *channel, xv::sync::SpinLock &lock, unsigned long deadline)
@brief 先订阅通道再释放调用方已持有的锁。唤醒、中断或绝对毫秒期限到达后重新取得锁。返回后重新检查条件。
```

<a id="process-wait-for-generation-be6ddc3dc"></a>
#### `xv::process::wait_for_generation`

[源码](../../../kernel/services/process/boundary/api.cppm#L63)

```doxygen
@fn void xv::process::wait_for_generation(unsigned long &generation, unsigned long observed, unsigned long deadline)
@brief 先订阅变化，再与已观察值比较。期限是绝对单调毫秒，~0UL 表示无期限。返回后重新检查代数。
```

<a id="process-poll-timer-tick-a23f4752c"></a>
#### `xv::process::poll_timer_tick`

[源码](../../../kernel/services/process/boundary/api.cppm#L64)

```doxygen
@fn void xv::process::poll_timer_tick(unsigned long milliseconds)
@brief 按照单调时钟的毫秒值通知到期 poll 等待。
```

<a id="process-next-timer-deadline-04ead5ec0"></a>
#### `xv::process::next_timer_deadline`

[源码](../../../kernel/services/process/boundary/api.cppm#L65)

```doxygen
@fn unsigned long xv::process::next_timer_deadline()
@brief 返回最早的绝对毫秒期限，未设置期限时返回 ~0UL。
```

<a id="process-create-kernel-task-e845f1a28"></a>
#### `xv::process::create_kernel_task`

[源码](../../../kernel/services/process/boundary/api.cppm#L67)

```doxygen
@fn void xv::process::create_kernel_task(const char *name, xv::routes::KernelWork work)
@brief 在启动阶段发布常驻内核任务。任务使用内核栈，在内核态运行。
```

<a id="process-dump-578e9bec9"></a>
#### `xv::process::dump`

[源码](../../../kernel/services/process/boundary/api.cppm#L68)

```doxygen
@fn void xv::process::dump()
@brief 将已登记的进程描述符状态打印到诊断输出。
```

<a id="process-snapshot-after-f3a2d3161"></a>
#### `xv::process::snapshot_after`

[源码](../../../kernel/services/process/boundary/api.cppm#L69)

```doxygen
@fn bool xv::process::snapshot_after(int after, ProcessInfo &result)
@brief 复制游标之后 PID 最小的进程快照。枚举结束时返回 false。
```

<a id="process-snapshot-thread-after-85cb064ec"></a>
#### `xv::process::snapshot_thread_after`

[源码](../../../kernel/services/process/boundary/api.cppm#L70)

```doxygen
@fn bool xv::process::snapshot_thread_after(int after, int pid, ThreadInfo &result)
@brief 复制游标之后 TID 最小的线程快照。非零 PID 限定线程组。枚举结束时返回 false。
```

<a id="process-inspect-files-8d1f5ee7d"></a>
#### `xv::process::inspect_files`

[源码](../../../kernel/services/process/boundary/api.cppm#L71)

```doxygen
@fn int xv::process::inspect_files(int pid, xv::fs::DescriptorVisitor visitor, void *output, unsigned inspector = ~0U)
@brief 按检查者权限遍历目标进程的打开文件摘要。传入空回调时只统计数量。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
@pre 回调在持有 fd 表锁时运行，不可睡眠或分配内存。
@return 描述符数量，失败返回负值。
```

<a id="process-inspect-exec-5ea3b3f3d"></a>
#### `xv::process::inspect_exec`

[源码](../../../kernel/services/process/boundary/api.cppm#L72)

```doxygen
@fn bool xv::process::inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector = ~0U)
@brief 按检查者权限复制目标进程的指定执行快照字段。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
```

<a id="process-copy-in-60ed3dedb"></a>
#### `xv::process::copy_in`

[源码](../../../kernel/services/process/boundary/api.cppm#L73)

```doxygen
@fn int xv::process::copy_in(void *destination, bool user, unsigned long source, unsigned long count)
@brief 从当前任务的用户地址或内核地址复制到内核缓冲区。成功返回 0，失败返回负值。
```

<a id="process-copy-out-d69ac1cbd"></a>
#### `xv::process::copy_out`

[源码](../../../kernel/services/process/boundary/api.cppm#L74)

```doxygen
@fn int xv::process::copy_out(bool user, unsigned long destination, const void *source, unsigned long count)
@brief 从内核缓冲区复制到当前任务的用户地址或内核地址。成功返回 0，失败返回负值。
```

### `boundary/execution.h`

<a id="process-systemcallarguments-559977695"></a>
#### `SystemCallArguments`

[源码](../../../kernel/services/process/boundary/execution.h#L5)

```doxygen
@brief 陷阱层与系统调用层之间传递的用户寄存器参数快照。
```

<a id="process-number-da808788b"></a>
#### `number`

[源码](../../../kernel/services/process/boundary/execution.h#L7)

```doxygen
@brief 按用户寄存器约定读取的系统调用号。
```

<a id="process-values-f02f2f400"></a>
#### `values`

[源码](../../../kernel/services/process/boundary/execution.h#L8)

```doxygen
@brief 按调用约定排列的六项用户参数。
```

<a id="process-userreturncontext-8e915212c"></a>
#### `UserReturnContext`

[源码](../../../kernel/services/process/boundary/execution.h#L11)

```doxygen
@brief 进入用户态前写入陷阱帧的内核返回元数据。
```

<a id="process-kernel-page-table-15733164e"></a>
#### `kernel_page_table`

[源码](../../../kernel/services/process/boundary/execution.h#L13)

```doxygen
@brief 下次来自用户态的陷阱要恢复的内核页表配置。
```

<a id="process-kernel-stack-top-4cafce62c"></a>
#### `kernel_stack_top`

[源码](../../../kernel/services/process/boundary/execution.h#L14)

```doxygen
@brief 用户陷阱进入时使用的任务内核栈顶地址。
```

<a id="process-trap-entry-b3d0c03bc"></a>
#### `trap_entry`

[源码](../../../kernel/services/process/boundary/execution.h#L15)

```doxygen
@brief 跳板保存用户寄存器后进入的内核指令地址。
```

<a id="process-hart-b0d1f3bec"></a>
#### `hart`

[源码](../../../kernel/services/process/boundary/execution.h#L16)

```doxygen
@brief 供下一次用户态陷阱读取的 hart 编号。
```

### `boundary/poll_entry.cppm`

<a id="process-pollentry-8d3c19596"></a>
#### `PollEntry`

[源码](../../../kernel/services/process/boundary/poll_entry.cppm#L5)

```doxygen
@brief 将 poll 等待与一个通道关联的侵入式节点。链接由等待注册表的锁保护。
```

### `boundary/poll_wait.cppm`

<a id="process-pollwait-c07098bb2"></a>
#### `PollWait`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L12)

```doxygen
@brief 绑定到一个任务的作用域等待。先订阅再检查条件，析构时取消期限并解除订阅。
```

<a id="process-inlinesubscriptions-abfd765ca"></a>
#### `InlineSubscriptions`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L16)

```doxygen
@brief 单个等待对象无需额外分配即可保存的订阅数量。
```

<a id="process-pollwait-e68a14b7e"></a>
#### `xv::process::PollWait::PollWait`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L18)

```doxygen
@fn constexpr xv::process::PollWait::PollWait(Process &process, WaitChannels &channels)
@brief 绑定到一个任务的作用域等待。先订阅再检查条件，析构时取消期限并解除订阅。
```

<a id="process-pollwait-0c028f77a"></a>
#### `xv::process::PollWait::~PollWait`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L23)

```doxygen
@fn xv::process::PollWait::~PollWait()
@brief 取消期限，清空通道订阅，释放本次等待拥有的后备页。
```

<a id="process-reservedwaits-32d3ca52f"></a>
#### `ReservedWaits`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L26)

```doxygen
@brief 每个进程描述符预留的免分配等待句柄槽数量。
```

<a id="process-open-4ac7b3378"></a>
#### `xv::process::PollWait::open`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L27)

```doxygen
@fn static PollWait *xv::process::PollWait::open(Process &process, WaitChannels &channels)
@brief 为指定执行上下文创建 poll 等待。优先使用预留槽，无法分配额外等待对象时返回空指针。
```

<a id="process-close-1d0351385"></a>
#### `xv::process::PollWait::close`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L28)

```doxygen
@fn static void xv::process::PollWait::close(PollWait &wait)
@brief 关闭通过 open 创建的等待对象。原引用与路由句柄随即失效。
```

<a id="process-watch-37244e124"></a>
#### `xv::process::PollWait::watch`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L29)

```doxygen
@fn void xv::process::PollWait::watch(void *channel)
@brief 订阅通道。依赖订阅之前用 failed 检查登记是否成功。
```

<a id="process-set-deadline-989625175"></a>
#### `xv::process::PollWait::set_deadline`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L30)

```doxygen
@fn void xv::process::PollWait::set_deadline(unsigned long milliseconds)
@brief 设定或替换绝对单调毫秒期限。
```

<a id="process-cancel-deadline-9002ff18c"></a>
#### `xv::process::PollWait::cancel_deadline`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L31)

```doxygen
@fn void xv::process::PollWait::cancel_deadline()
@brief 移除期限并保留已有通道订阅。
```

<a id="process-sleep-b81152b82"></a>
#### `xv::process::PollWait::sleep`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L32)

```doxygen
@fn void xv::process::PollWait::sleep(bool interruptible = true)
@brief 等待通道通知或期限到达。interruptible 为真时，信号也可使等待返回。返回后重新检查调用方条件。
```

<a id="process-failed-9102ad5cb"></a>
#### `xv::process::PollWait::failed`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L34)

```doxygen
@fn bool xv::process::PollWait::failed() const
@brief 返回是否因资源不足未能完成订阅。
```

<a id="process-triggered-c3cce8f67"></a>
#### `xv::process::PollWait::triggered`

[源码](../../../kernel/services/process/boundary/poll_wait.cppm#L39)

```doxygen
@fn bool xv::process::PollWait::triggered() const
@brief 返回通道或期限是否已经触发本次等待。
```

### `boundary/process.cppm`

<a id="process-wire-service-routes-fa96e9208"></a>
#### `xv::process::wire_service_routes`

[源码](../../../kernel/services/process/boundary/process.cppm#L5)

```doxygen
@fn void xv::process::wire_service_routes()
@brief 在内核装配期间绑定进程、执行和 poll 路由。必须在第一次进程请求前调用一次。
@pre 在第一次进程路由请求前调用一次。
```

### `boundary/route_contracts.inc`

<a id="process-process-claim-terminal-a55d5e28c"></a>
#### `xv::routes::process_claim_terminal`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L1)

```doxygen
@var xv::routes::process_claim_terminal
@brief 按会话权限规则关联控制终端。成功返回 0，失败返回负值。
```

<a id="process-process-copy-in-4fc4a3feb"></a>
#### `xv::routes::process_copy_in`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L2)

```doxygen
@var xv::routes::process_copy_in
@brief 从当前任务的用户地址或内核地址复制到内核缓冲区。成功返回 0，失败返回负值。
```

<a id="process-process-cpu-id-625bdbc5d"></a>
#### `xv::routes::process_cpu_id`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L3)

```doxygen
@var xv::routes::process_cpu_id
@brief 返回当前 hart 编号。需要保持本地身份稳定时应关闭中断。
```

<a id="process-process-cpu-statistics-824e6eb21"></a>
#### `xv::routes::process_cpu_statistics`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L4)

```doxygen
@var xv::routes::process_cpu_statistics
@brief 复制指定 hart 的用户、系统、空闲和中断计数。索引超限时返回 false。
```

<a id="process-process-create-kernel-task-df60c5e5b"></a>
#### `xv::routes::process_create_kernel_task`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L5)

```doxygen
@var xv::routes::process_create_kernel_task
@brief 在启动阶段发布常驻内核任务。任务使用内核栈，在内核态运行。
```

<a id="process-process-create-session-96df1f64f"></a>
#### `xv::routes::process_create_session`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L6)

```doxygen
@var xv::routes::process_create_session
@brief 为符合条件的调用方建立会话及进程组。成功返回新会话 ID，失败返回 -1。
```

<a id="process-process-create-thread-c72e1a94d"></a>
#### `xv::routes::process_create_thread`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L7)

```doxygen
@var xv::routes::process_create_thread
@brief 在线程组内建立执行上下文。入口是用户指令地址，栈顶须 16 字节对齐，TLS 用于初始化线程指针。成功返回正 TID，失败返回负 errno。
```

<a id="process-process-current-address-space-if-running-f8cc21a6b"></a>
#### `xv::routes::process_current_address_space_if_running`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L8)

```doxygen
@var xv::routes::process_current_address_space_if_running
@brief 借用当前任务的用户地址空间。空闲 hart 或纯内核任务返回空指针。
```

<a id="process-process-has-current-task-6b24b8d74"></a>
#### `xv::routes::process_has_current_task`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L9)

```doxygen
@var xv::routes::process_has_current_task
@brief 判断当前 hart 是否正在运行用户线程或内核任务。
```

<a id="process-process-running-thread-id-8e7c733d8"></a>
#### `xv::routes::process_running_thread_id`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L10)

```doxygen
@var xv::routes::process_running_thread_id
@brief 返回当前任务的执行标识。空闲时返回 0，内核任务使用负标识。
```

<a id="process-process-current-filesystem-worker-5b6ff8342"></a>
#### `xv::routes::process_current_filesystem_worker`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L11)

```doxygen
@var xv::routes::process_current_filesystem_worker
@brief 检查当前任务的文件系统工作线程标记。空闲时返回 false。
```

<a id="process-process-current-kernel-stack-58d9390e2"></a>
#### `xv::routes::process_current_kernel_stack`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L12)

```doxygen
@var xv::routes::process_current_kernel_stack
@brief 返回当前任务的内核栈基址。空闲时返回 0。
```

<a id="process-process-current-cpu-lock-depth-29a6ca3ca"></a>
#### `xv::routes::process_current_cpu_lock_depth`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L13)

```doxygen
@var xv::routes::process_current_cpu_lock_depth
@brief 返回同步服务记录的本地关中断嵌套深度。
```

<a id="process-process-current-cpu-identity-a1cef739d"></a>
#### `xv::routes::process_current_cpu_identity`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L14)

```doxygen
@var xv::routes::process_current_cpu_identity
@brief 返回同步服务用于标识当前 hart 的不透明标识。
```

<a id="process-process-load-current-executable-ab4ced78c"></a>
#### `xv::routes::process_load_current_executable`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L15)

```doxygen
@var xv::routes::process_load_current_executable
@brief 从调用方持有的内存缓冲区装载程序。路径用于记录映像名，参数和环境向量以空指针结束。成功返回参数个数，失败返回负值。
```

<a id="process-process-current-address-space-16d62c3f6"></a>
#### `xv::routes::process_current_address_space`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L16)

```doxygen
@var xv::routes::process_current_address_space
@brief 借用当前用户任务的地址空间。调用前必须确认用户地址空间存在。
```

<a id="process-process-file-context-99801e648"></a>
#### `xv::routes::process_file_context`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L17)

```doxygen
@var xv::routes::process_file_context
@brief 借用当前用户线程组共享的文件系统上下文。引用随该上下文失效。
```

<a id="process-process-pin-current-file-76e7f9ccd"></a>
#### `xv::routes::process_pin_current_file`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L18)

```doxygen
@var xv::routes::process_pin_current_file
@brief 为本次系统调用借用 FD 对应的文件。固定引用可跨并发 close 或 FD 复用，失败返回空指针。
```

<a id="process-process-deliver-signals-c2b921d13"></a>
#### `xv::routes::process_deliver_signals`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L19)

```doxygen
@var xv::routes::process_deliver_signals
@brief 在返回用户态前处理当前任务的停止、继续、终止和用户信号处理器。
```

<a id="process-process-detach-terminal-cb9491750"></a>
#### `xv::routes::process_detach_terminal`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L20)

```doxygen
@var xv::routes::process_detach_terminal
@brief 移除仍指向该终端的会话关联。
```

<a id="process-process-dump-e1042a6a1"></a>
#### `xv::routes::process_dump`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L21)

```doxygen
@var xv::routes::process_dump
@brief 将已登记的进程描述符状态打印到诊断输出。
```

<a id="process-process-enter-user-mappings-671ce2137"></a>
#### `xv::routes::process_enter_user_mappings`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L22)

```doxygen
@var xv::routes::process_enter_user_mappings
@brief 返回用户态前刷新并发布本 hart 使用的映射版本。最后一次版本检查在关中断状态下执行。
```

<a id="process-process-execute-779a25bd8"></a>
#### `xv::routes::process_execute`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L23)

```doxygen
@var xv::routes::process_execute
@brief 用当前进程与指定路径、参数及环境调用装载器。成功返回参数个数，失败返回负值。
```

<a id="process-process-exit-process-8c0503db8"></a>
#### `xv::routes::process_exit_process`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L24)

```doxygen
@var xv::routes::process_exit_process
@brief 请求整个线程组退出，记录普通退出状态。该接口不返回。
```

<a id="process-process-exit-thread-addef658d"></a>
#### `xv::routes::process_exit_thread`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L25)

```doxygen
@var xv::routes::process_exit_thread
@brief 结束当前线程并保存 join 结果。最后一个活线程完成进程退出。
```

<a id="process-process-fork-process-96d98cd4d"></a>
#### `xv::routes::process_fork_process`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L26)

```doxygen
@var xv::routes::process_fork_process
@brief 复制调用方的地址空间、文件上下文和进程状态。父进程得到子 PID，子进程得到 0，失败返回负值。
```

<a id="process-process-get-process-group-68909402c"></a>
#### `xv::routes::process_get_process_group`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L27)

```doxygen
@var xv::routes::process_get_process_group
@brief 返回当前进程的进程组 ID。
```

<a id="process-process-get-session-56c010f12"></a>
#### `xv::routes::process_get_session`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L28)

```doxygen
@var xv::routes::process_get_session
@brief 返回进程所属会话的 ID。PID 为 0 表示查询调用方，找不到会话时返回 -1。
```

<a id="process-process-inspect-exec-28ae5024c"></a>
#### `xv::routes::process_inspect_exec`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L29)

```doxygen
@var xv::routes::process_inspect_exec
@brief 按检查者权限复制目标进程的指定执行快照字段。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
```

<a id="process-process-inspect-files-177fb64ef"></a>
#### `xv::routes::process_inspect_files`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L30)

```doxygen
@var xv::routes::process_inspect_files
@brief 按检查者权限遍历目标进程的打开文件摘要。传入空回调时只统计数量。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
```

<a id="process-process-join-thread-f13bff275"></a>
#### `xv::routes::process_join_thread`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L31)

```doxygen
@var xv::routes::process_join_thread
@brief 等待同组线程退出，可把结果写到用户地址。成功返回 0，失败返回负 errno。状态写回失败时仍可重试 join。
```

<a id="process-process-kill-eacbb1147"></a>
#### `xv::routes::process_kill`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L32)

```doxygen
@var xv::routes::process_kill
@brief 对指定用户进程发出传统终止请求。成功返回 0，无法终止目标时返回 -1。
```

<a id="process-process-leave-user-mappings-d421f93df"></a>
#### `xv::routes::process_leave_user_mappings`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L33)

```doxygen
@var xv::routes::process_leave_user_mappings
@brief 在用户陷阱入口标记本 hart 已离开用户映射，并通知映射版本等待者。应在重新开中断前调用。
```

<a id="process-process-may-read-terminal-b02ea6e12"></a>
#### `xv::routes::process_may_read_terminal`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L34)

```doxygen
@var xv::routes::process_may_read_terminal
@brief 按前台作业控制规则判断当前任务能否读取该终端。
```

<a id="process-process-pin-controlling-terminal-e38423f2e"></a>
#### `xv::routes::process_pin_controlling_terminal`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L35)

```doxygen
@var xv::routes::process_pin_controlling_terminal
@brief 固定调用方控制终端的生命周期。成功后通过设备服务释放引用。无终端或固定失败时返回空指针。
```

<a id="process-process-post-terminal-interrupt-df79be2ad"></a>
#### `xv::routes::process_post_terminal_interrupt`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L36)

```doxygen
@var xv::routes::process_post_terminal_interrupt
@brief 向终端前台进程组投递信号，后续处理由延迟通知路径完成。
```

<a id="process-process-prepare-interruptible-sleep-0e4237ffc"></a>
#### `xv::routes::process_prepare_interruptible_sleep`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L37)

```doxygen
@var xv::routes::process_prepare_interruptible_sleep
@brief 在持有条件锁时登记可被信号打断的等待。睡眠前释放条件锁。
```

<a id="process-process-prepare-sleep-f78cdd6f2"></a>
#### `xv::routes::process_prepare_sleep`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L38)

```doxygen
@var xv::routes::process_prepare_sleep
@brief 在持有外部条件锁时将当前任务登记到等待通道。先释放条件锁，再调用 sleep。
```

<a id="process-process-reclaim-inactive-mappings-93a9b2844"></a>
#### `xv::routes::process_reclaim_inactive_mappings`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L39)

```doxygen
@var xv::routes::process_reclaim_inactive_mappings
@brief 请求内存服务回收非活动进程映射，返回累计回收页数。
```

<a id="process-process-send-signal-f1a50ab43"></a>
#### `xv::routes::process_send_signal`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L40)

```doxygen
@var xv::routes::process_send_signal
@brief 向进程或进程组发送标准信号。正值指 PID，0 指本组，小于 -1 指指定组。信号号为 0 时只检查目标和权限。
```

<a id="process-process-set-process-group-2150c8ba4"></a>
#### `xv::routes::process_set_process_group`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L41)

```doxygen
@var xv::routes::process_set_process_group
@brief 在会话、亲子关系与 exec 约束下修改进程组。PID 为 0 表示自身，组为 0 表示目标 PID。
```

<a id="process-process-set-signal-disposition-8186545ff"></a>
#### `xv::routes::process_set_signal_disposition`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L42)

```doxygen
@var xv::routes::process_set_signal_disposition
@brief 更新当前进程的传统默认或忽略动作。返回旧动作，参数不受支持时返回 -1。
```

<a id="process-process-set-terminal-foreground-abffa1e48"></a>
#### `xv::routes::process_set_terminal_foreground`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L43)

```doxygen
@var xv::routes::process_set_terminal_foreground
@brief 为控制终端设置前台进程组。目标组必须属于同一会话。
```

<a id="process-process-signal-thread-b7f0e164b"></a>
#### `xv::routes::process_signal_thread`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L44)

```doxygen
@var xv::routes::process_signal_thread
@brief 向同组线程发送信号。成功返回 0，失败返回负 errno。
```

<a id="process-process-sleep-586a07a36"></a>
#### `xv::routes::process_sleep`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L45)

```doxygen
@var xv::routes::process_sleep
@brief 当先前登记仍有效时挂起任务。登记后先到达的唤醒会取消本次睡眠。
```

<a id="process-process-snapshot-after-f8139171b"></a>
#### `xv::routes::process_snapshot_after`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L46)

```doxygen
@var xv::routes::process_snapshot_after
@brief 复制游标之后 PID 最小的进程快照。枚举结束时返回 false。
```

<a id="process-process-snapshot-thread-after-3d3982fbf"></a>
#### `xv::routes::process_snapshot_thread_after`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L47)

```doxygen
@var xv::routes::process_snapshot_thread_after
@brief 复制游标之后 TID 最小的线程快照。非零 PID 限定线程组。枚举结束时返回 false。
```

<a id="process-process-synchronize-file-mappings-3f82a30f8"></a>
#### `xv::routes::process_synchronize_file_mappings`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L48)

```doxygen
@var xv::routes::process_synchronize_file_mappings
@brief 文件后端先发布变化，随后推进映射版本并等待使用旧版本的 hart 离开。调用点必须允许等待。
```

<a id="process-process-system-statistics-fefcd737b"></a>
#### `xv::routes::process_system_statistics`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L49)

```doxygen
@var xv::routes::process_system_statistics
@brief 取得全局任务切换与用户任务创建计数的值快照。
```

<a id="process-process-terminal-foreground-bbca100bd"></a>
#### `xv::routes::process_terminal_foreground`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L50)

```doxygen
@var xv::routes::process_terminal_foreground
@brief 查询调用方控制终端的前台进程组。终端不匹配时返回负值。
```

<a id="process-process-wait-08af3c3a2"></a>
#### `xv::routes::process_wait`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L51)

```doxygen
@var xv::routes::process_wait
@brief 回收任意已退出的子进程。状态地址非零时写入普通退出状态。成功返回子 PID，失败返回 -1。
```

<a id="process-process-wait-for-child-62b26362f"></a>
#### `xv::routes::process_wait_for_child`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L52)

```doxygen
@var xv::routes::process_wait_for_child
@brief 按 PID 或进程组选取子进程事件。-1 代表任意子进程，0 代表本组，小于 -1 代表指定组。状态地址为 0 时丢弃编码状态。无事件的非阻塞等待返回 0，失败返回 -1。
```

<a id="process-process-wait-for-generation-1beda7b37"></a>
#### `xv::routes::process_wait_for_generation`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L53)

```doxygen
@var xv::routes::process_wait_for_generation
@brief 先订阅变化，再与已观察值比较。期限是绝对单调毫秒，~0UL 表示无期限。返回后重新检查代数。
```

<a id="process-process-wait-locked-until-0aed0056b"></a>
#### `xv::routes::process_wait_locked_until`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L54)

```doxygen
@var xv::routes::process_wait_locked_until
@brief 先订阅通道再释放调用方已持有的锁。唤醒、中断或绝对毫秒期限到达后重新取得锁。返回后重新检查条件。
```

<a id="process-process-wait-word-4ee58fd9d"></a>
#### `xv::routes::process_wait_word`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L55)

```doxygen
@var xv::routes::process_wait_word
@brief 当对齐的用户字仍等于预期值时登记组内等待。期限是绝对单调毫秒，0 表示无限期。字值不符、访问失败、中断、超时或资源不足会返回对应负 errno。返回后重新检查字值。
```

<a id="process-process-wake-word-3c563e0b8"></a>
#### `xv::routes::process_wake_word`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L56)

```doxygen
@var xv::routes::process_wake_word
@brief 唤醒当前线程组内该对齐用户字上的等待者，最多唤醒指定数量。返回实际唤醒数，参数无效时返回负 errno。
```

<a id="process-process-wakeup-97686070c"></a>
#### `xv::routes::process_wakeup`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L57)

```doxygen
@var xv::routes::process_wakeup
@brief 唤醒通道上的普通等待者，并通知该通道的 poll 订阅。
```

<a id="process-process-wakeup-one-bbd2e7443"></a>
#### `xv::routes::process_wakeup_one`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L58)

```doxygen
@var xv::routes::process_wakeup_one
@brief 最多唤醒一个普通等待者，同时通知该通道上的 poll 订阅。
```

<a id="process-process-task-id-0b6c3e2e7"></a>
#### `xv::routes::process_task_id`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L59)

```doxygen
@var xv::routes::process_task_id
@brief 返回线程组共享的用户 PID。纯内核任务没有用户 PID。
```

<a id="process-process-task-is-killed-b86f5bacd"></a>
#### `xv::routes::process_task_is_killed`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L60)

```doxygen
@var xv::routes::process_task_is_killed
@brief 检查当前操作是否应因信号、传统 kill、其他线程 exec 或组退出而结束。发现用户处理器时会标记当前系统调用已中断。
```

<a id="process-process-task-kernel-stack-57654a9f4"></a>
#### `xv::routes::process_task_kernel_stack`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L61)

```doxygen
@var xv::routes::process_task_kernel_stack
@brief 返回描述符内核栈的基址。
```

<a id="process-process-task-mark-filesystem-worker-aa7f5bbea"></a>
#### `xv::routes::process_task_mark_filesystem_worker`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L62)

```doxygen
@var xv::routes::process_task_mark_filesystem_worker
@brief 标记当前执行上下文为文件系统工作线程，供文件系统路由判断。
```

<a id="process-process-task-request-kill-621764c9c"></a>
#### `xv::routes::process_task_request_kill`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L63)

```doxygen
@var xv::routes::process_task_request_kill
@brief 设置描述符的传统 kill 标记。
```

<a id="process-process-task-signal-action-34dff2e32"></a>
#### `xv::routes::process_task_signal_action`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L64)

```doxygen
@var xv::routes::process_task_signal_action
@brief 使用可选用户缓冲区读取或安装信号动作。restorer 是用户返回跳板，成功返回 0，验证或复制失败返回 -1。
```

<a id="process-process-task-signal-mask-8b9aa532f"></a>
#### `xv::routes::process_task_signal_mask`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L65)

```doxygen
@var xv::routes::process_task_signal_mask
@brief 修改当前线程的信号掩码并可写回旧值。对应用户地址为 0 时跳过该项复制。
```

<a id="process-process-task-signal-pending-7bf5b3700"></a>
#### `xv::routes::process_task_signal_pending`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L66)

```doxygen
@var xv::routes::process_task_signal_pending
@brief 向指定用户地址写入已阻塞、尚待处理的信号掩码。
```

<a id="process-process-task-signal-return-f4d71a0ca"></a>
#### `xv::routes::process_task_signal_return`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L67)

```doxygen
@var xv::routes::process_task_signal_return
@brief 验证用户信号帧并恢复用户寄存器。成功返回帧中保存的返回寄存器值。
```

<a id="process-process-task-signal-suspend-ac7ece301"></a>
#### `xv::routes::process_task_signal_suspend`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L68)

```doxygen
@var xv::routes::process_task_signal_suspend
@brief 从用户地址临时安装掩码并等待。被已捕获信号中断时返回 -EINTR，其余失败或终止情形返回 -1。
```

<a id="process-process-task-termination-status-2c8a7d152"></a>
#### `xv::routes::process_task_termination_status`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L69)

```doxygen
@var xv::routes::process_task_termination_status
@brief 返回普通终止状态，可通过可选内核输出指针取得选中的终止信号。
```

<a id="process-process-task-thread-id-11244f1b2"></a>
#### `xv::routes::process_task_thread_id`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L70)

```doxygen
@var xv::routes::process_task_thread_id
@brief 返回描述符的执行标识。用户线程用正 TID，内核任务用负标识。
```

<a id="process-process-task-trap-frame-address-1ad39889c"></a>
#### `xv::routes::process_task_trap_frame_address`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L71)

```doxygen
@var xv::routes::process_task_trap_frame_address
@brief 返回分配给此线程的陷阱帧用户虚拟地址。
```

<a id="process-process-credentials-snapshot-6398b0741"></a>
#### `xv::routes::process_credentials_snapshot`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L72)

```doxygen
@var xv::routes::process_credentials_snapshot
@brief 返回当前任务的凭据值快照。无用户进程资源时返回默认凭据。
```

<a id="process-process-credentials-set-uid-61dcd6aaa"></a>
#### `xv::routes::process_credentials_set_uid`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L73)

```doxygen
@var xv::routes::process_credentials_set_uid
@brief 按权限修改有效 UID。root 在 effective_only 为 false 时还会修改真实和保存 UID。成功返回 0，无权限或 ID 无效返回 -1。
```

<a id="process-process-credentials-set-gid-cc780d8d7"></a>
#### `xv::routes::process_credentials_set_gid`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L74)

```doxygen
@var xv::routes::process_credentials_set_gid
@brief 按权限修改有效 GID。root 在 effective_only 为 false 时还会修改真实和保存 GID。成功返回 0，无权限或 ID 无效返回 -1。
```

<a id="process-process-credentials-set-mask-0951cb984"></a>
#### `xv::routes::process_credentials_set_mask`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L75)

```doxygen
@var xv::routes::process_credentials_set_mask
@brief 更新掩码并保留低 9 个权限位，返回旧的文件创建掩码。
```

<a id="process-process-credentials-set-groups-464c493e9"></a>
#### `xv::routes::process_credentials_set_groups`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L76)

```doxygen
@var xv::routes::process_credentials_set_groups
@brief 替换补充组。要求有效 UID 为 0，组数不超过 16，内核数组在调用期间有效。
```

<a id="process-process-task-pin-cpu-9a032f3f4"></a>
#### `xv::routes::process_task_pin_cpu`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L77)

```doxygen
@var xv::routes::process_task_pin_cpu
@brief 将当前任务限制在指定 hart。索引不合法时返回 -1。
```

<a id="process-process-task-begin-system-call-6d03472cd"></a>
#### `xv::routes::process_task_begin_system_call`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L78)

```doxygen
@var xv::routes::process_task_begin_system_call
@brief 在分派系统调用之前清除该次调用的信号中断标记。
```

<a id="process-process-task-finish-system-call-0b2607968"></a>
#### `xv::routes::process_task_finish_system_call`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L79)

```doxygen
@var xv::routes::process_task_finish_system_call
@brief 释放本次调用固定的文件引用，根据标志、信号和返回值处理继续、重启或中断。重启路径恢复首个参数寄存器。
```

<a id="process-process-task-stop-requested-113a9ca0e"></a>
#### `xv::routes::process_task_stop_requested`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L80)

```doxygen
@var xv::routes::process_task_stop_requested
@brief 判断当前线程是否有适用的作业控制停止信号。检查过程可能领取组信号。
```

<a id="process-process-task-debug-name-ded0c7d47"></a>
#### `xv::routes::process_task_debug_name`

[源码](../../../kernel/services/process/boundary/route_contracts.inc#L81)

```doxygen
@var xv::routes::process_task_debug_name
@brief 借用描述符内部的有界任务名称。应在描述符失效前完成复制。
```

### `boundary/scheduler_requests.cppm`

<a id="process-scheduler-c0c4cf859"></a>
#### `Scheduler`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L9)

```doxygen
@brief 生命周期与等待服务使用的调度接收者契约，负责发布、挂起、让出与本地时钟钩子。
```

<a id="process-name-9d257a365"></a>
#### `xv::process::Scheduler::name`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L15)

```doxygen
@fn virtual const char *xv::process::Scheduler::name() const = 0
@brief 返回实现提供的静态名称。调用方借用字符串，无需释放。
```

<a id="process-run-d5ef2d66a"></a>
#### `xv::process::Scheduler::run`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L16)

```doxygen
@fn [[noreturn]] virtual void xv::process::Scheduler::run() = 0
@brief 在当前 hart 进入调度循环，不返回。
```

<a id="process-suspend-cb37ca7da"></a>
#### `xv::process::Scheduler::suspend`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L18)

```doxygen
@fn virtual void xv::process::Scheduler::suspend() = 0
@brief 持当前进程锁并关闭中断时切回调度器。调用前释放其他锁。
```

<a id="process-yield-7f8f84270"></a>
#### `xv::process::Scheduler::yield`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L19)

```doxygen
@fn virtual void xv::process::Scheduler::yield() = 0
@brief 主动提供一次调度机会。
```

<a id="process-make-runnable-90b73dc58"></a>
#### `xv::process::Scheduler::make_runnable`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L21)

```doxygen
@fn virtual void xv::process::Scheduler::make_runnable(Process &process) = 0
@brief 持目标进程锁时发布一次可运行队列项。
```

<a id="process-timer-tick-397712d97"></a>
#### `xv::process::Scheduler::timer_tick`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L24)

```doxygen
@fn virtual bool xv::process::Scheduler::timer_tick()
@brief 在本地时钟中断且关闭中断时执行调度钩子。返回是否应考虑切换任务。
```

<a id="process-schedulerrequests-2e6259e9e"></a>
#### `SchedulerRequests`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L34)

```doxygen
@brief 保存可运行发布和挂起两个借用回调。接收者或绑定端点必须持续有效。
```

<a id="process-schedulerrequests-86a2a43d6"></a>
#### `xv::process::SchedulerRequests::SchedulerRequests`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L36)

```doxygen
@fn constexpr xv::process::SchedulerRequests::SchedulerRequests(Scheduler &receiver)
@brief 保存可运行发布和挂起两个借用回调。接收者或绑定端点必须持续有效。
```

<a id="process-schedulerrequests-c30ecdd75"></a>
#### `xv::process::SchedulerRequests::SchedulerRequests`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L46)

```doxygen
@fn constexpr xv::process::SchedulerRequests::SchedulerRequests(xv::routes::BoundRequest<Process &> enqueue, xv::routes::BoundRequest<> wait)
@brief 保存可运行发布和挂起两个借用回调。接收者或绑定端点必须持续有效。
```

<a id="process-make-runnable-567693359"></a>
#### `make_runnable`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L52)

```doxygen
@brief 持目标进程锁时发布一次可运行队列项。
```

<a id="process-suspend-1484ce203"></a>
#### `suspend`

[源码](../../../kernel/services/process/boundary/scheduler_requests.cppm#L53)

```doxygen
@brief 持当前进程锁并关闭中断时切回调度器。调用前释放其他锁。
```

### `boundary/signal.h`

<a id="process-sighup-9b0f44f1f"></a>
#### `SIGHUP`

[源码](../../../kernel/services/process/boundary/signal.h#L3)

```doxygen
@brief 终端挂断信号。
```

<a id="process-sigint-2a3f68178"></a>
#### `SIGINT`

[源码](../../../kernel/services/process/boundary/signal.h#L4)

```doxygen
@brief 交互式中断信号。
```

<a id="process-sigbus-8d37fc06d"></a>
#### `SIGBUS`

[源码](../../../kernel/services/process/boundary/signal.h#L5)

```doxygen
@brief 总线错误信号。
```

<a id="process-sigkill-9af95f1d8"></a>
#### `SIGKILL`

[源码](../../../kernel/services/process/boundary/signal.h#L6)

```doxygen
@brief 不可捕获、不可阻塞的终止信号。
```

<a id="process-sigusr1-c18360639"></a>
#### `SIGUSR1`

[源码](../../../kernel/services/process/boundary/signal.h#L7)

```doxygen
@brief 第一个用户自定义信号。
```

<a id="process-sigsegv-d6d798c0a"></a>
#### `SIGSEGV`

[源码](../../../kernel/services/process/boundary/signal.h#L8)

```doxygen
@brief 非法内存访问信号。
```

<a id="process-sigusr2-851e18bd2"></a>
#### `SIGUSR2`

[源码](../../../kernel/services/process/boundary/signal.h#L9)

```doxygen
@brief 第二个用户自定义信号。
```

<a id="process-sigpipe-28d02ad76"></a>
#### `SIGPIPE`

[源码](../../../kernel/services/process/boundary/signal.h#L10)

```doxygen
@brief 向已无读端的管道或套接字写入时使用的信号。
```

<a id="process-sigterm-1bcc64909"></a>
#### `SIGTERM`

[源码](../../../kernel/services/process/boundary/signal.h#L11)

```doxygen
@brief 请求终止的信号。
```

<a id="process-sigchld-728c5c701"></a>
#### `SIGCHLD`

[源码](../../../kernel/services/process/boundary/signal.h#L12)

```doxygen
@brief 子进程发生可报告状态变化时使用的通知信号。
```

<a id="process-sigcont-aff49e37a"></a>
#### `SIGCONT`

[源码](../../../kernel/services/process/boundary/signal.h#L13)

```doxygen
@brief 恢复已停止的进程组。
```

<a id="process-sigstop-d4546c32f"></a>
#### `SIGSTOP`

[源码](../../../kernel/services/process/boundary/signal.h#L14)

```doxygen
@brief 不可捕获、不可阻塞的作业控制停止信号。
```

<a id="process-sigtstp-ff4e60506"></a>
#### `SIGTSTP`

[源码](../../../kernel/services/process/boundary/signal.h#L15)

```doxygen
@brief 交互式作业控制停止信号。
```

<a id="process-sigttin-da3395ced"></a>
#### `SIGTTIN`

[源码](../../../kernel/services/process/boundary/signal.h#L16)

```doxygen
@brief 后台进程组读取控制终端时使用的作业控制信号。
```

<a id="process-signal-exit-status-731aae7b7"></a>
#### `SIGNAL_EXIT_STATUS`

[源码](../../../kernel/services/process/boundary/signal.h#L19)

```doxygen
@brief 将终止信号号转换为传统 wait 返回的普通状态。
```

<a id="process-signal-default-0870327ad"></a>
#### `SIGNAL_DEFAULT`

[源码](../../../kernel/services/process/boundary/signal.h#L21)

```doxygen
@brief 选择内核默认信号动作。
```

<a id="process-signal-ignore-acc8adc17"></a>
#### `SIGNAL_IGNORE`

[源码](../../../kernel/services/process/boundary/signal.h#L22)

```doxygen
@brief 忽略支持该动作的信号。
```

### `boundary/signal_abi.h`

<a id="process-sigset-t-acf9f1093"></a>
#### `sigset_t`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L5)

```doxygen
@brief 信号集合，位 n 对应信号 n。
```

<a id="process-sig-atomic-t-2ce5216b1"></a>
#### `sig_atomic_t`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L6)

```doxygen
@brief 供信号处理器使用的信号 ABI 整数类型。
```

<a id="process-sighandler-t-6e43d6b15"></a>
#### `sighandler_t`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L7)

```doxygen
@brief 接收已投递信号号的用户处理函数类型。
```

<a id="process-sig-dfl-00a23da8d"></a>
#### `SIG_DFL`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L8)

```doxygen
@brief 选择内核默认信号动作的指针哨兵。
```

<a id="process-sig-ign-599b277dc"></a>
#### `SIG_IGN`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L9)

```doxygen
@brief 选择忽略信号动作的指针哨兵。
```

<a id="process-sig-err-0c3d489fa"></a>
#### `SIG_ERR`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L10)

```doxygen
@brief 信号包装接口用于表示失败的指针哨兵。
```

<a id="process-sig-block-bd0a2d9d5"></a>
#### `SIG_BLOCK`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L11)

```doxygen
@brief 将给定集合加入已阻塞的信号。
```

<a id="process-sig-unblock-006d2d845"></a>
#### `SIG_UNBLOCK`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L12)

```doxygen
@brief 从已阻塞的信号中移除给定集合。
```

<a id="process-sig-setmask-3c46e14a4"></a>
#### `SIG_SETMASK`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L13)

```doxygen
@brief 用给定集合替换线程的阻塞掩码。
```

<a id="process-sa-nodefer-1f1eea3c9"></a>
#### `SA_NODEFER`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L14)

```doxygen
@brief 允许处理器运行期间继续接收当前信号，除非动作掩码显式阻塞它。
```

<a id="process-sa-resethand-fe5ae7b75"></a>
#### `SA_RESETHAND`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L15)

```doxygen
@brief 选中处理器交付一次后恢复默认动作。
```

<a id="process-sa-restart-267301a40"></a>
#### `SA_RESTART`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L16)

```doxygen
@brief 允许支持重启的系统调用在信号中断后重启。
```

<a id="process-sigaction-1571a1896"></a>
#### `sigaction`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L17)

```doxygen
@brief 用户态信号动作 ABI，包含处理器地址、执行期间的掩码和行为标志。
```

<a id="process-eintr-a09ff314d"></a>
#### `EINTR`

[源码](../../../kernel/services/process/boundary/signal_abi.h#L24)

```doxygen
@brief 系统调用被信号中断时使用的错误号。
```

### `boundary/status.h`

<a id="process-processinfo-7672fc40f"></a>
#### `ProcessInfo`

[源码](../../../kernel/services/process/boundary/status.h#L5)

```doxygen
@brief 进程首领的值快照，供进程列表和 procfs 使用。记录不含借用指针。
```

<a id="process-threadinfo-cf225bd7b"></a>
#### `ThreadInfo`

[源码](../../../kernel/services/process/boundary/status.h#L14)

```doxygen
@brief 单个执行上下文的值快照，包含线程标识、运行状态和累计调度计时。
```

<a id="process-credentialstate-6774b0a45"></a>
#### `CredentialState`

[源码](../../../kernel/services/process/boundary/status.h#L21)

```doxygen
@brief 凭据值快照，groups 只有前 group_count 项有效。
```

<a id="process-execfield-8177caa84"></a>
#### `ExecField`

[源码](../../../kernel/services/process/boundary/status.h#L30)

```doxygen
@brief 选择执行快照字段。参数与环境按 NUL 分隔，Executable 代表映像路径。
```

<a id="process-cpu-8c035ffee"></a>
#### `Cpu`

[源码](../../../kernel/services/process/boundary/status.h#L35)

```doxygen
@brief 一个 hart 上的用户、内核及空闲 tick 和外部中断计数。
```

<a id="process-system-813071c42"></a>
#### `System`

[源码](../../../kernel/services/process/boundary/status.h#L40)

```doxygen
@brief 全局调度总数与用户执行上下文创建总数。
```

### `boundary/wait.h`

<a id="process-waithandle-d3a6146a0"></a>
#### `WaitHandle`

[源码](../../../kernel/services/process/boundary/wait.h#L5)

```doxygen
@brief 进程路由返回的不透明等待句柄。打开成功后应恰好关闭一次，关闭后的令牌无效。
```

<a id="process-operator-bool-6f331fb1e"></a>
#### `xv::process::WaitHandle::operator bool`

[源码](../../../kernel/services/process/boundary/wait.h#L8)

```doxygen
@fn explicit constexpr xv::process::WaitHandle::operator bool() const
@brief 判断打开操作是否生成了有效句柄。
```

### `boundary/wait_status.h`

<a id="process-wnohang-37ec7405d"></a>
#### `WNOHANG`

[源码](../../../kernel/services/process/boundary/wait_status.h#L4)

```doxygen
@brief 有匹配子进程但没有可报告事件时立即返回 0。
```

<a id="process-wuntraced-0615c834b"></a>
#### `WUNTRACED`

[源码](../../../kernel/services/process/boundary/wait_status.h#L5)

```doxygen
@brief 允许 waitpid 返回待处理的子进程停止事件。
```

<a id="process-wcontinued-e46621743"></a>
#### `WCONTINUED`

[源码](../../../kernel/services/process/boundary/wait_status.h#L6)

```doxygen
@brief 允许 waitpid 返回待处理的子进程继续事件。
```

<a id="process-wifexited-91933e569"></a>
#### `WIFEXITED`

[源码](../../../kernel/services/process/boundary/wait_status.h#L7)

```doxygen
@brief 判断编码等待状态是否表示正常退出。
```

<a id="process-wexitstatus-853a5bcde"></a>
#### `WEXITSTATUS`

[源码](../../../kernel/services/process/boundary/wait_status.h#L8)

```doxygen
@brief 在 WIFEXITED 为真后提取普通退出状态的低八位。
```

<a id="process-wifstopped-fdfbca43b"></a>
#### `WIFSTOPPED`

[源码](../../../kernel/services/process/boundary/wait_status.h#L9)

```doxygen
@brief 判断编码等待状态是否表示子进程已停止。
```

<a id="process-wstopsig-3639b17e4"></a>
#### `WSTOPSIG`

[源码](../../../kernel/services/process/boundary/wait_status.h#L10)

```doxygen
@brief 在 WIFSTOPPED 为真后提取停止信号。
```

<a id="process-wifcontinued-ef1c1ab40"></a>
#### `WIFCONTINUED`

[源码](../../../kernel/services/process/boundary/wait_status.h#L11)

```doxygen
@brief 判断编码等待状态是否表示子进程已继续。
```

<a id="process-wifsignaled-51f141851"></a>
#### `WIFSIGNALED`

[源码](../../../kernel/services/process/boundary/wait_status.h#L12)

```doxygen
@brief 判断子进程是否因信号终止。
```

<a id="process-wtermsig-64fa3950b"></a>
#### `WTERMSIG`

[源码](../../../kernel/services/process/boundary/wait_status.h#L13)

```doxygen
@brief 在 WIFSIGNALED 为真后提取终止信号。
```

## 地址空间同步

### `modules/address_space/internal/api.cppm`

<a id="process-synchronize-address-space-4737a937c"></a>
#### `xv::process::synchronize_address_space`

[源码](../../../kernel/services/process/modules/address_space/internal/api.cppm#L8)

```doxygen
@fn bool xv::process::synchronize_address_space(const xv::memory::AddressSpace &)
@brief 当前任务使用指定地址空间时同步文件映射。若调用点关闭中断且不能等待，返回 false。
```

<a id="process-wake-address-space-cbf9c1bf8"></a>
#### `xv::process::wake_address_space`

[源码](../../../kernel/services/process/modules/address_space/internal/api.cppm#L9)

```doxygen
@fn void xv::process::wake_address_space(const xv::memory::AddressSpace &)
@brief 通知等待该地址空间具备用户态进入条件的任务。没有当前任务时不执行唤醒。
```

<a id="process-wait-address-space-245d9db5a"></a>
#### `xv::process::wait_address_space`

[源码](../../../kernel/services/process/modules/address_space/internal/api.cppm#L10)

```doxygen
@fn void xv::process::wait_address_space(const xv::memory::AddressSpace &)
@brief 等待该地址空间的用户态进入条件变化，使用短期限。调用方返回后重试检查。
```

<a id="process-leave-user-mappings-fbf2019e5"></a>
#### `xv::process::leave_user_mappings`

[源码](../../../kernel/services/process/modules/address_space/internal/api.cppm#L11)

```doxygen
@fn void xv::process::leave_user_mappings()
@brief 在用户陷阱入口标记本 hart 已离开用户映射，并通知映射版本等待者。应在重新开中断前调用。
```

<a id="process-enter-user-mappings-3263a6b28"></a>
#### `xv::process::enter_user_mappings`

[源码](../../../kernel/services/process/modules/address_space/internal/api.cppm#L12)

```doxygen
@fn void xv::process::enter_user_mappings()
@brief 返回用户态前刷新并发布本 hart 使用的映射版本。最后一次版本检查在关中断状态下执行。
```

<a id="process-synchronize-file-mappings-fd5523c1c"></a>
#### `xv::process::synchronize_file_mappings`

[源码](../../../kernel/services/process/modules/address_space/internal/api.cppm#L13)

```doxygen
@fn void xv::process::synchronize_file_mappings()
@brief 文件后端先发布变化，随后推进映射版本并等待使用旧版本的 hart 离开。调用点必须允许等待。
```

## 架构与执行

### `modules/arch/internal/api.cppm`

<a id="process-cpu-statistics-0f9629832"></a>
#### `xv::process::cpu_statistics`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L17)

```doxygen
@fn bool xv::process::cpu_statistics(unsigned cpu, CpuStatistics &result)
@brief 复制指定 hart 的用户、系统、空闲和中断计数。索引超限时返回 false。
```

<a id="process-system-statistics-6da719ed0"></a>
#### `xv::process::system_statistics`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L18)

```doxygen
@fn SystemStatistics xv::process::system_statistics()
@brief 取得全局任务切换与用户任务创建计数的值快照。
```

<a id="process-account-timer-c8afa39d3"></a>
#### `xv::process::account_timer`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L19)

```doxygen
@fn void xv::process::account_timer(bool from_user)
@brief 按中断发生在用户态、内核态还是空闲状态，为当前 hart 记录计时 tick。
```

<a id="process-account-external-interrupt-9cf7888dc"></a>
#### `xv::process::account_external_interrupt`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L20)

```doxygen
@fn void xv::process::account_external_interrupt()
@brief 增加当前 hart 的外部中断计数。
```

<a id="process-account-dispatch-f5316ba7f"></a>
#### `xv::process::account_dispatch`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L21)

```doxygen
@fn void xv::process::account_dispatch()
@brief 记录一次任务调度。
```

<a id="process-wire-execution-routes-c50d98d46"></a>
#### `xv::process::wire_execution_routes`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L22)

```doxygen
@fn void xv::process::wire_execution_routes()
@brief 在启动时绑定上下文执行、陷阱帧和系统调用寄存器路由。
```

<a id="process-cpu-id-d1b899638"></a>
#### `xv::process::cpu_id`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L24)

```doxygen
@fn int xv::process::cpu_id()
@brief 返回当前 hart 编号。需要保持本地身份稳定时应关闭中断。
```

<a id="process-current-f902f0c6d"></a>
#### `xv::process::current`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L25)

```doxygen
@fn Process *xv::process::current()
@brief 短暂关中断以读取当前 hart 的任务指针。空闲时返回空指针，返回值是借用引用。
```

<a id="process-account-created-59288d8cc"></a>
#### `xv::process::account_created`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L28)

```doxygen
@fn void xv::process::account_created()
@brief 新用户执行上下文发布后增加全局创建计数。
```

<a id="process-first-return-112e9d1c0"></a>
#### `xv::process::first_return`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L29)

```doxygen
@fn void xv::process::first_return()
@brief 首次调度进程时进入用户返回路径。调度器带进程锁进入，首个任务还会装载启动用户程序。
```

<a id="process-make-execution-runnable-6818e23b2"></a>
#### `xv::process::make_execution_runnable`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L30)

```doxygen
@fn void xv::process::make_execution_runnable(Process &process)
@brief 将可运行任务交给调度器。调用方持有进程锁。
```

<a id="process-suspend-execution-72f503a8f"></a>
#### `xv::process::suspend_execution`

[源码](../../../kernel/services/process/modules/arch/internal/api.cppm#L31)

```doxygen
@fn void xv::process::suspend_execution()
@brief 切回当前 hart 的调度器上下文。调用前将任务移出运行状态，关闭中断，且仅持有该进程锁。
```

### `modules/arch/cpu.cppm`

<a id="process-cpustate-626bbeb3f"></a>
#### `CpuState`

[源码](../../../kernel/services/process/modules/arch/cpu.cppm#L12)

```doxygen
@brief 每 hart 保存的调度器上下文和当前任务槽。本地访问需要关中断。
```

<a id="process-current-cpu-f1ae1cc86"></a>
#### `xv::process::current_cpu`

[源码](../../../kernel/services/process/modules/arch/cpu.cppm#L18)

```doxygen
@fn CpuState *xv::process::current_cpu()
@brief 借用当前 hart 的状态。使用该引用期间保持中断关闭。
```

<a id="process-cpu-at-69aceec33"></a>
#### `xv::process::cpu_at`

[源码](../../../kernel/services/process/modules/arch/cpu.cppm#L19)

```doxygen
@fn CpuState *xv::process::cpu_at(int index)
@brief 借用已验证索引对应的 hart 状态。跨 hart 访问需要调用方提供同步。
```

<a id="process-pin-scheduling-task-932689249"></a>
#### `xv::process::detail::pin_scheduling_task`

[源码](../../../kernel/services/process/modules/arch/cpu.cppm#L24)

```doxygen
@fn void xv::process::detail::pin_scheduling_task(xv::scheduling::Task &task, int hart)
@brief 通过调度器为已登记任务设置 CPU 亲和性。hart 编号应事先验证。
```

### `modules/arch/registers.cppm`

<a id="process-context-77f0e8754"></a>
#### `Context`

[源码](../../../kernel/services/process/modules/arch/registers.cppm#L5)

```doxygen
@brief 寄存器切换保存的 RISC-V 被调用方保存寄存器。布局必须符合 swtch.S 约定。
```

<a id="process-trapframe-0032b80e8"></a>
#### `TrapFrame`

[源码](../../../kernel/services/process/modules/arch/registers.cppm#L25)

```doxygen
@brief 用户寄存器和陷阱跳板元数据，布局与陷阱汇编共用。
```

<a id="process-swtch-f48d6855f"></a>
#### `xv::process::swtch`

[源码](../../../kernel/services/process/modules/arch/registers.cppm#L72)

```doxygen
@fn void xv::process::swtch(Context *old_context, Context *new_context)
@brief 保存当前 RISC-V 内核上下文并恢复目标上下文。两个上下文记录在切换期间都必须有效。
```

## 凭据

### `modules/credentials/policy.cppm`

<a id="process-credentials-f12214e5b"></a>
#### `Credentials`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L10)

```doxygen
@brief 同一线程组共享的凭据对象，通过内部锁保护更新与值快照。
```

<a id="process-snapshot-91605e3a2"></a>
#### `xv::process::Credentials::snapshot`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L14)

```doxygen
@fn CredentialState xv::process::Credentials::snapshot() const
@brief 在凭据锁下复制真实、有效、保存的身份，以及补充组和文件创建掩码。返回值独立于锁的生命周期。
```

<a id="process-inherit-e461a6eea"></a>
#### `xv::process::Credentials::inherit`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L16)

```doxygen
@fn void xv::process::Credentials::inherit(const Credentials &parent)
@brief 继承父对象的快照。先读取父对象，再在目标锁下写入，避免同时持有两把凭据锁。
```

<a id="process-set-uid-7129ca194"></a>
#### `xv::process::Credentials::set_uid`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L18)

```doxygen
@fn int xv::process::Credentials::set_uid(unsigned value, bool effective_only = false)
@brief 按权限修改有效 UID。root 在 effective_only 为 false 时还会修改真实和保存 UID。成功返回 0，无权限或 ID 无效返回 -1。
```

<a id="process-set-gid-6de91f06a"></a>
#### `xv::process::Credentials::set_gid`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L26)

```doxygen
@fn int xv::process::Credentials::set_gid(unsigned value, bool effective_only = false)
@brief 按权限修改有效 GID。root 在 effective_only 为 false 时还会修改真实和保存 GID。成功返回 0，无权限或 ID 无效返回 -1。
```

<a id="process-set-groups-e407d355e"></a>
#### `xv::process::Credentials::set_groups`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L34)

```doxygen
@fn int xv::process::Credentials::set_groups(const unsigned *groups, unsigned count)
@brief 替换补充组。要求有效 UID 为 0，组数不超过 16，内核数组在调用期间有效。
```

<a id="process-apply-exec-a7a299148"></a>
#### `xv::process::Credentials::apply_exec`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L44)

```doxygen
@fn void xv::process::Credentials::apply_exec(unsigned uid, unsigned gid, unsigned mode)
@brief 根据映像模式应用 setuid/setgid 位，再更新保存的用户和组身份。
```

<a id="process-set-mask-7c8ea4484"></a>
#### `xv::process::Credentials::set_mask`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L51)

```doxygen
@fn unsigned xv::process::Credentials::set_mask(unsigned mask)
@brief 更新掩码并保留低 9 个权限位，返回旧的文件创建掩码。
```

<a id="process-may-signal-0b673283d"></a>
#### `xv::process::Credentials::may_signal`

[源码](../../../kernel/services/process/modules/credentials/policy.cppm#L53)

```doxygen
@fn static bool xv::process::Credentials::may_signal(const CredentialState &sender, const CredentialState &target)
@brief 检查发送方是否为 root，或发送方真实、有效 UID 是否匹配目标的真实、保存 UID。
```

## 映像装载

### `modules/exec/internal/api.cppm`

<a id="process-executableloader-793107315"></a>
#### `ExecutableLoader`

[源码](../../../kernel/services/process/modules/exec/internal/api.cppm#L10)

```doxygen
@brief 从文件系统或启动缓冲区装载并提交进程映像的内部契约。
```

<a id="process-name-5df5afda5"></a>
#### `xv::process::ExecutableLoader::name`

[源码](../../../kernel/services/process/modules/exec/internal/api.cppm#L16)

```doxygen
@fn virtual const char *xv::process::ExecutableLoader::name() const = 0
@brief 返回实现提供的静态名称。调用方借用字符串，无需释放。
```

<a id="process-load-f2bfeb172"></a>
#### `xv::process::ExecutableLoader::load`

[源码](../../../kernel/services/process/modules/exec/internal/api.cppm#L19)

```doxygen
@fn virtual int xv::process::ExecutableLoader::load(Process &process, const char *path, char *const *arguments, char *const *environment) = 0
@brief 从文件系统准备并提交新映像。路径和参数由内核传入。失败时保留旧地址空间及寄存器，成功返回参数个数。
```

<a id="process-load-memory-f874e314f"></a>
#### `xv::process::ExecutableLoader::load_memory`

[源码](../../../kernel/services/process/modules/exec/internal/api.cppm#L22)

```doxygen
@fn virtual int xv::process::ExecutableLoader::load_memory(Process &process, const void *bytes, unsigned long length, const char *path, char *const *arguments, char *const *environment) = 0
@brief 从调用方持有的字节缓冲区准备并提交新映像。整个调用期间缓冲区必须有效。成功返回参数个数，失败保留旧映像。
@param bytes 调用期间保持有效的映像缓冲区。
@param length 缓冲区字节数。
@param path 用于执行快照的诊断路径。
```

<a id="process-executable-loader-8dc4f4e84"></a>
#### `xv::process::executable_loader`

[源码](../../../kernel/services/process/modules/exec/internal/api.cppm#L32)

```doxygen
@fn ExecutableLoader &xv::process::executable_loader()
@brief 借用内核配置的可执行文件装载器。该对象的生命周期覆盖整个内核运行期。
```

<a id="process-execute-372173749"></a>
#### `xv::process::execute`

[源码](../../../kernel/services/process/modules/exec/internal/api.cppm#L33)

```doxygen
@fn int xv::process::execute(const char *path, char *const *arguments, char *const *environment = nullptr)
@brief 用当前进程与指定路径、参数及环境调用装载器。成功返回参数个数，失败返回负值。
```

### `modules/exec/elf_format.cppm`

<a id="process-elfhdr-ff5a2a8bf"></a>
#### `elfhdr`

[源码](../../../kernel/services/process/modules/exec/elf_format.cppm#L10)

```doxygen
@brief 装载器用于验证候选映像的 ELF64 文件头。
```

<a id="process-proghdr-144912d6e"></a>
#### `proghdr`

[源码](../../../kernel/services/process/modules/exec/elf_format.cppm#L30)

```doxygen
@brief 描述 ELF64 文件分段及其虚拟映射的程序头。
```

### `modules/exec/elf_loader.cppm`

<a id="process-elfloader-9e4d3b2d0"></a>
#### `ElfLoader`

[源码](../../../kernel/services/process/modules/exec/elf_loader.cppm#L7)

```doxygen
@brief 用于文件系统映像与启动内存映像的 ELF64 装载实现。
```

<a id="process-name-359e516de"></a>
#### `xv::process::ElfLoader::name`

[源码](../../../kernel/services/process/modules/exec/elf_loader.cppm#L13)

```doxygen
@fn const char *xv::process::ElfLoader::name() const override
@brief 返回实现提供的静态名称。调用方借用字符串，无需释放。
```

<a id="process-load-e6dbd6f4d"></a>
#### `xv::process::ElfLoader::load`

[源码](../../../kernel/services/process/modules/exec/elf_loader.cppm#L18)

```doxygen
@fn int xv::process::ElfLoader::load(Process &process, const char *path, char *const *arguments, char *const *environment) override
@brief 从文件系统准备并提交新映像。路径和参数由内核传入。失败时保留旧地址空间及寄存器，成功返回参数个数。
```

<a id="process-load-memory-84a204ae6"></a>
#### `xv::process::ElfLoader::load_memory`

[源码](../../../kernel/services/process/modules/exec/elf_loader.cppm#L21)

```doxygen
@fn int xv::process::ElfLoader::load_memory(Process &process, const void *bytes, unsigned long length, const char *path, char *const *arguments, char *const *environment) override
@brief 从调用方持有的字节缓冲区准备并提交新映像。整个调用期间缓冲区必须有效。成功返回参数个数，失败保留旧映像。
@param bytes 调用期间保持有效的映像缓冲区。
@param length 缓冲区字节数。
@param path 用于执行快照的诊断路径。
```

### `modules/exec/snapshot.cppm`

<a id="process-snapshot-4aff10298"></a>
#### `Snapshot`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L12)

```doxygen
@brief 共享不可变后备页的执行元数据快照。最后一个所有者释放时归还页。
```

<a id="process-sink-b4d86f1ad"></a>
#### `Sink`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L16)

```doxygen
@brief 同步消费一段快照字节的回调。返回 false 时停止并报告失败。
```

<a id="process-swap-0ad9f0c7c"></a>
#### `xv::exec::Snapshot::swap`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L23)

```doxygen
@fn void xv::exec::Snapshot::swap(Snapshot &other)
@brief 交换两个执行快照的所有权，引用计数保持不变。
```

<a id="process-inherit-1ffaf96b2"></a>
#### `xv::exec::Snapshot::inherit`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L30)

```doxygen
@fn void xv::exec::Snapshot::inherit(const Snapshot &source)
@brief 取得来源快照的字符句柄引用并释放原快照。调用方必须在取得引用期间保持来源稳定。
```

<a id="process-reset-c8596197c"></a>
#### `xv::exec::Snapshot::reset`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L42)

```doxygen
@fn void xv::exec::Snapshot::reset()
@brief 释放当前快照的引用。最后一个所有者离开时归还全部后备页。
```

<a id="process-prepare-92c5bbf0b"></a>
#### `xv::exec::Snapshot::prepare`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L49)

```doxygen
@fn bool xv::exec::Snapshot::prepare(const char *path, char *const *arguments, char *const *environment)
@brief 从 NUL 结尾的路径和参数、环境向量构造新快照。任何超限、读取或页分配失败都保留旧快照。
```

<a id="process-copy-a502b8946"></a>
#### `xv::exec::Snapshot::copy`

[源码](../../../kernel/services/process/modules/exec/snapshot.cppm#L72)

```doxygen
@fn bool xv::exec::Snapshot::copy(Field field,void *context,Sink sink) const
@brief 按所选字段向回调传递执行快照的字节段。路径不含尾部 NUL，参数和环境保留各条目的 NUL 分隔。
```

## 进程与线程生命周期

### `modules/lifecycle/descriptor.cppm`

<a id="process-processstate-53f39fecb"></a>
#### `ProcessState`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L20)

```doxygen
@brief 管理器、等待通道与执行代码共用的任务生命周期状态。
```

<a id="process-process-ee75e56a1"></a>
#### `Process`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L32)

```doxygen
@brief 保存基本身份、锁和生命周期状态的执行描述符。记录和资源由管理模块查找。
```

<a id="process-id-0050d7f68"></a>
#### `xv::process::Process::id`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L41)

```doxygen
@fn int xv::process::Process::id() const
@brief 返回线程组共享的用户 PID。纯内核任务没有用户 PID。
```

<a id="process-group-leader-6d8868cc0"></a>
#### `xv::process::Process::group_leader`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L42)

```doxygen
@fn Process & xv::process::Process::group_leader()
@brief 借用线程组首领。没有单独首领时返回自身。
```

<a id="process-threaded-group-b360de572"></a>
#### `xv::process::Process::threaded_group`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L43)

```doxygen
@fn bool xv::process::Process::threaded_group() const
@brief 检查线程组是否已经发布过多线程执行状态。
```

<a id="process-group-exit-requested-1e983a9d0"></a>
#### `xv::process::Process::group_exit_requested`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L44)

```doxygen
@fn bool xv::process::Process::group_exit_requested() const
@brief 检查线程组是否已发布统一退出请求。
```

<a id="process-exec-stopped-85153a671"></a>
#### `xv::process::Process::exec_stopped`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L45)

```doxygen
@fn bool xv::process::Process::exec_stopped() const
@brief 检查是否由另一线程持有 exec 转换，并要求本线程停止以排空旧映像。
```

<a id="process-prepare-exec-1498ecff0"></a>
#### `xv::process::Process::prepare_exec`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L47)

```doxygen
@fn bool xv::process::Process::prepare_exec()
@brief 预留当前线程组的 exec 转换并等待同组线程退出。失败返回 false，成功后必须调用 finish_exec 结束转换。
@return 成功返回 true，并要求后续调用 finish_exec。
```

<a id="process-finish-exec-2c23847bc"></a>
#### `xv::process::Process::finish_exec`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L48)

```doxygen
@fn void xv::process::Process::finish_exec()
@brief 结束当前线程持有的 exec 转换，在需要时把新的执行元数据发布到首领记录。
```

<a id="process-request-group-exit-a311ad8f9"></a>
#### `xv::process::Process::request_group_exit`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L49)

```doxygen
@fn void xv::process::Process::request_group_exit(int status, int signal)
@brief 为线程组写入首个退出状态及信号，后续请求保留既有结果。该逻辑只对多线程组生效。
```

<a id="process-thread-id-42aa7519d"></a>
#### `xv::process::Process::thread_id`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L52)

```doxygen
@fn int xv::process::Process::thread_id() const
@brief 返回描述符的执行标识。用户线程用正 TID，内核任务用负标识。
```

<a id="process-debug-name-7182d2a33"></a>
#### `xv::process::Process::debug_name`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L56)

```doxygen
@fn const char *xv::process::Process::debug_name() const
@brief 借用描述符内部的有界任务名称。应在描述符失效前完成复制。
```

<a id="process-mark-filesystem-worker-709696944"></a>
#### `xv::process::Process::mark_filesystem_worker`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L63)

```doxygen
@fn void xv::process::Process::mark_filesystem_worker()
@brief 标记当前执行上下文为文件系统工作线程，供文件系统路由判断。
```

<a id="process-filesystem-worker-d3da524dd"></a>
#### `xv::process::Process::filesystem_worker`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L64)

```doxygen
@fn bool xv::process::Process::filesystem_worker() const
@brief 读取该执行上下文的文件系统工作线程标记。
```

<a id="process-is-killed-3b8915ed5"></a>
#### `xv::process::Process::is_killed`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L65)

```doxygen
@fn bool xv::process::Process::is_killed() const
@brief 检查当前操作是否应因信号、传统 kill、其他线程 exec 或组退出而结束。发现用户处理器时会标记当前系统调用已中断。
```

<a id="process-request-kill-ac77dc804"></a>
#### `xv::process::Process::request_kill`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L66)

```doxygen
@fn void xv::process::Process::request_kill()
@brief 设置描述符的传统 kill 标记。
```

<a id="process-termination-status-6857f8985"></a>
#### `xv::process::Process::termination_status`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L67)

```doxygen
@fn int xv::process::Process::termination_status(int *signal = nullptr) const
@brief 返回普通终止状态，可通过可选内核输出指针取得选中的终止信号。
```

<a id="process-signal-action-66bf14a8e"></a>
#### `xv::process::Process::signal_action`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L68)

```doxygen
@fn int xv::process::Process::signal_action(int signal, unsigned long action, unsigned long old, unsigned long restorer)
@brief 使用可选用户缓冲区读取或安装信号动作。restorer 是用户返回跳板，成功返回 0，验证或复制失败返回 -1。
```

<a id="process-signal-mask-4b9e299c4"></a>
#### `xv::process::Process::signal_mask`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L70)

```doxygen
@fn int xv::process::Process::signal_mask(int how, unsigned long set, unsigned long old)
@brief 修改当前线程的信号掩码并可写回旧值。对应用户地址为 0 时跳过该项复制。
```

<a id="process-signal-pending-f6a71234b"></a>
#### `xv::process::Process::signal_pending`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L71)

```doxygen
@fn int xv::process::Process::signal_pending(unsigned long set)
@brief 向指定用户地址写入已阻塞、尚待处理的信号掩码。
```

<a id="process-signal-suspend-d4a26e279"></a>
#### `xv::process::Process::signal_suspend`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L72)

```doxygen
@fn int xv::process::Process::signal_suspend(unsigned long set)
@brief 从用户地址临时安装掩码并等待。被已捕获信号中断时返回 -EINTR，其余失败或终止情形返回 -1。
```

<a id="process-signal-return-3b36e25ee"></a>
#### `xv::process::Process::signal_return`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L73)

```doxygen
@fn unsigned long xv::process::Process::signal_return()
@brief 验证用户信号帧并恢复用户寄存器。成功返回帧中保存的返回寄存器值。
```

<a id="process-begin-system-call-52e12fc51"></a>
#### `xv::process::Process::begin_system_call`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L74)

```doxygen
@fn void xv::process::Process::begin_system_call()
@brief 在分派系统调用之前清除该次调用的信号中断标记。
```

<a id="process-finish-system-call-b6f9c4901"></a>
#### `xv::process::Process::finish_system_call`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L75)

```doxygen
@fn long xv::process::Process::finish_system_call(unsigned flags, unsigned long argument, long result)
@brief 释放本次调用固定的文件引用，根据标志、信号和返回值处理继续、重启或中断。重启路径恢复首个参数寄存器。
```

<a id="process-stop-requested-f4c8619fc"></a>
#### `xv::process::Process::stop_requested`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L77)

```doxygen
@fn inline bool xv::process::Process::stop_requested() const
@brief 判断当前线程是否有适用的作业控制停止信号。检查过程可能领取组信号。
```

<a id="process-pin-cpu-eed94daaf"></a>
#### `xv::process::Process::pin_cpu`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L79)

```doxygen
@fn int xv::process::Process::pin_cpu(int index)
@brief 将当前任务限制在指定 hart。索引不合法时返回 -1。
```

<a id="process-scheduling-task-e6a4d8fb4"></a>
#### `xv::process::Process::scheduling_task`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L80)

```doxygen
@fn xv::scheduling::Task *xv::process::Process::scheduling_task() const
@brief 借用描述符关联的调度任务。借用不能超过描述符生命周期。
```

<a id="process-kernel-stack-516cc1258"></a>
#### `xv::process::Process::kernel_stack`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L81)

```doxygen
@fn unsigned long xv::process::Process::kernel_stack() const
@brief 返回描述符内核栈的基址。
```

<a id="process-trap-frame-address-0d9d0f525"></a>
#### `xv::process::Process::trap_frame_address`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L82)

```doxygen
@fn unsigned long xv::process::Process::trap_frame_address() const
@brief 返回分配给此线程的陷阱帧用户虚拟地址。
```

<a id="process-registers-210b8425c"></a>
#### `xv::process::Process::registers`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L83)

```doxygen
@fn TrapFrame *xv::process::Process::registers()
@brief 借用保存的寄存器帧。纯内核任务可以没有用户帧。
```

<a id="process-create-image-5d42c2a7a"></a>
#### `xv::process::Process::create_image`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L85)

```doxygen
@fn bool xv::process::Process::create_image(AddressSpace &image, bool describe = true)
@brief 初始化待提交的地址空间，可按 describe 参数配置布局元数据。分配失败时返回 false。
```

<a id="process-commit-image-f32eb0aea"></a>
#### `xv::process::Process::commit_image`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L86)

```doxygen
@fn void xv::process::Process::commit_image(AddressSpace &image, unsigned long entry, unsigned long stack, unsigned long arguments, const char *path, unsigned long environment = 0, ExecSnapshot *snapshot = nullptr)
@brief 提交候选地址空间并设置用户入口、栈、参数以及执行快照。调用方已预留 exec 并排空同组执行。
```

<a id="process-task_token-d76961b75"></a>
#### `xv::process::Process::task_token`

[源码](../../../kernel/services/process/modules/lifecycle/descriptor.cppm#L40)

```doxygen
@fn ProcessToken xv::process::Process::task_token() const
@brief 取得当前描述符的持久凭证。释放任务生命周期保护前复制该值。
```

## 管理模块接口

### `modules/manager/families/family_record.cppm`

<a id="process-familyrecord-985be6458"></a>
#### `FamilyRecord`

[源码](../../../kernel/services/process/modules/manager/families/family_record.cppm#L8)

```doxygen
@brief 由进程存储持有的亲子关系、等待事件和领取记录。
```

<a id="process-detached-53a6b7f5e"></a>
#### `xv::process::FamilyRecord::detached`

[源码](../../../kernel/services/process/modules/manager/families/family_record.cppm#L11)

```doxygen
@fn bool xv::process::FamilyRecord::detached() const
@brief 检查亲子链、事件队列和领取状态是否均已清理。
```

### `modules/manager/families/process_families_manager.cppm`

<a id="process-processfamiliesmanager-d2c4f2958"></a>
#### `ProcessFamiliesManager`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L12)

```doxygen
@brief 管理父子关系、等待队列及延迟 SIGCHLD 通知。关系锁保护拓扑，子进程锁保护过程状态，通知有独立队列锁。
```

<a id="process-processfamiliesmanager-6d1da8f8c"></a>
#### `xv::process::ProcessFamiliesManager::ProcessFamiliesManager`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L15)

```doxygen
@fn constexpr explicit xv::process::ProcessFamiliesManager::ProcessFamiliesManager(ProcessStore &store)
@brief 管理父子关系、等待队列及延迟 SIGCHLD 通知。关系锁保护拓扑，子进程锁保护过程状态，通知有独立队列锁。
```

<a id="process-initialize-2c65b34fd"></a>
#### `xv::process::ProcessFamiliesManager::initialize`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L17)

```doxygen
@fn void xv::process::ProcessFamiliesManager::initialize()
@brief 在发布管理器之前初始化延迟通知队列的独立锁。
```

<a id="process-attach-533a3d7a8"></a>
#### `xv::process::ProcessFamiliesManager::attach`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L18)

```doxygen
@fn void xv::process::ProcessFamiliesManager::attach(Process &parent, Process &child)
@brief 在持有亲子关系锁时，把已摘链的子进程加入父进程的子列表。
```

<a id="process-detach-870887386"></a>
#### `xv::process::ProcessFamiliesManager::detach`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L19)

```doxygen
@fn void xv::process::ProcessFamiliesManager::detach(Process &child)
@brief 在亲子关系锁下摘除子进程及其父级事件队列链接。
```

<a id="process-queue-notification-4782972ea"></a>
#### `xv::process::ProcessFamiliesManager::queue_notification`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L20)

```doxygen
@fn void xv::process::ProcessFamiliesManager::queue_notification(Process &child)
@brief 将子进程放入延迟通知队列。已排队通知会合并。
```

<a id="process-pop-notification-009dcfb81"></a>
#### `xv::process::ProcessFamiliesManager::pop_notification`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L21)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::pop_notification()
@brief 取出下一个通知项。队列为空返回空指针，调用方持有亲子关系锁以保护描述符。
```

<a id="process-parent-9e94d4cf4"></a>
#### `xv::process::ProcessFamiliesManager::parent`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L23)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::parent(Process &child)
@brief 在持有亲子关系锁时借用父进程。子进程未关联时返回空指针。
```

<a id="process-first-child-b837cd8c4"></a>
#### `xv::process::ProcessFamiliesManager::first_child`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L24)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::first_child(Process &parent)
@brief 在亲子关系锁下借用首个子进程，列表为空返回空指针。
```

<a id="process-next-sibling-80ac6f512"></a>
#### `xv::process::ProcessFamiliesManager::next_sibling`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L25)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::next_sibling(Process &child)
@brief 在亲子关系锁下取得下一个同级子进程，末尾返回空指针。
```

<a id="process-first-event-035e89f51"></a>
#### `xv::process::ProcessFamiliesManager::first_event`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L26)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::first_event(Process &parent, unsigned kind)
@brief 在亲子关系锁下读取队头。事件索引 0、1、2 分别对应退出、停止和继续。
```

<a id="process-next-event-1dc7cbb09"></a>
#### `xv::process::ProcessFamiliesManager::next_event`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L27)

```doxygen
@fn Process *xv::process::ProcessFamiliesManager::next_event(Process &child, unsigned kind)
@brief 在亲子关系锁下读取同一事件队列的下一项。
```

<a id="process-has-event-5a6054968"></a>
#### `xv::process::ProcessFamiliesManager::has_event`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L28)

```doxygen
@fn bool xv::process::ProcessFamiliesManager::has_event(Process &child, unsigned kind)
@brief 在亲子关系锁下判断子进程是否登记了指定事件。
```

<a id="process-wait-channel-a2340d4f3"></a>
#### `xv::process::ProcessFamiliesManager::wait_channel`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L29)

```doxygen
@fn void *xv::process::ProcessFamiliesManager::wait_channel(Process &parent)
@brief 取得父进程等待子事件的通道键。键的生命周期随父进程的存储记录。
```

<a id="process-refresh-events-129b8f6e8"></a>
#### `xv::process::ProcessFamiliesManager::refresh_events`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L30)

```doxygen
@fn void xv::process::ProcessFamiliesManager::refresh_events(Process &child, bool exited, bool stop_pending)
@brief 同时持有亲子关系锁和子进程锁，按执行状态整理退出、停止和继续队列。
@pre 同时持有亲子关系锁和子进程锁。
```

<a id="process-report-stop-d28b53189"></a>
#### `xv::process::ProcessFamiliesManager::report_stop`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L31)

```doxygen
@fn void xv::process::ProcessFamiliesManager::report_stop(Process &child)
@brief 持有子进程锁时记录停止并设置延迟通知标记。调用方另行通知队列。
@pre 持有子进程锁。
```

<a id="process-report-continue-c6f3295d8"></a>
#### `xv::process::ProcessFamiliesManager::report_continue`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L32)

```doxygen
@fn void xv::process::ProcessFamiliesManager::report_continue(Process &child)
@brief 持有子进程锁时记录继续并设置延迟通知标记。调用方另行通知队列。
@pre 持有子进程锁。
```

<a id="process-take-notification-232180533"></a>
#### `xv::process::ProcessFamiliesManager::take_notification`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L33)

```doxygen
@fn bool xv::process::ProcessFamiliesManager::take_notification(Process &child)
@brief 持有子进程锁时读取并清除延迟信号标记。可供 waitpid 消费的事件仍保留。
```

<a id="process-wait-claimed-8d30eae38"></a>
#### `xv::process::ProcessFamiliesManager::wait_claimed`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L34)

```doxygen
@fn bool xv::process::ProcessFamiliesManager::wait_claimed(Process &child)
@brief 判断是否已有等待者领取该事件以便向用户态写回状态。
```

<a id="process-claim-wait-5f23c968c"></a>
#### `xv::process::ProcessFamiliesManager::claim_wait`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L35)

```doxygen
@fn void xv::process::ProcessFamiliesManager::claim_wait(Process &child, int tid)
@brief 在亲子关系锁和子进程锁下为当前等待 TID 保留事件。
```

<a id="process-release-wait-d899338c0"></a>
#### `xv::process::ProcessFamiliesManager::release_wait`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L36)

```doxygen
@fn void xv::process::ProcessFamiliesManager::release_wait(Process &child)
@brief 状态写回结束后释放保留标记。调用时同时持有亲子关系锁和子进程锁。
@pre 持有亲子关系锁和子进程锁。
```

<a id="process-consume-wait-event-3b3170dbc"></a>
#### `xv::process::ProcessFamiliesManager::consume_wait_event`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L37)

```doxygen
@fn void xv::process::ProcessFamiliesManager::consume_wait_event(Process &child, bool stopped)
@brief 成功写回后消耗一次停止或继续事件。解锁前再刷新队列。
```

<a id="process-clear-wait-record-84bf5e972"></a>
#### `xv::process::ProcessFamiliesManager::clear_wait_record`

[源码](../../../kernel/services/process/modules/manager/families/process_families_manager.cppm#L38)

```doxygen
@fn void xv::process::ProcessFamiliesManager::clear_wait_record(Process &child)
@brief 取消延迟通知并重置子进程等待状态，为描述符复用做准备。
```

### `modules/manager/groups/platform.cppm`

<a id="process-allocate-group-object-7c2da4b75"></a>
#### `xv::process::detail::allocate_group_object`

[源码](../../../kernel/services/process/modules/manager/groups/platform.cppm#L6)

```doxygen
@fn void *xv::process::detail::allocate_group_object(unsigned long bytes, unsigned long alignment)
@brief 按大小与对齐分配组或会话存储。持有组锁期间也可调用，不进入睡眠。
```

<a id="process-free-group-object-060449b37"></a>
#### `xv::process::detail::free_group_object`

[源码](../../../kernel/services/process/modules/manager/groups/platform.cppm#L7)

```doxygen
@fn void xv::process::detail::free_group_object(void *page)
@brief 在不进入睡眠的情况下归还组或会话存储。
```

<a id="process-group-fail-7915a35b0"></a>
#### `xv::process::detail::group_fail`

[源码](../../../kernel/services/process/modules/manager/groups/platform.cppm#L8)

```doxygen
@fn void xv::process::detail::group_fail(const char *message)
@brief 报告无法恢复的进程组不变量错误并停止内核。
```

### `modules/manager/groups/process_groups.cppm`

<a id="process-session-0de43f7c3"></a>
#### `Session`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L12)

```doxygen
@brief 会话持有的控制终端和前台组，由进程组锁保护。
```

<a id="process-processgroup-af9c823e6"></a>
#### `ProcessGroup`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L20)

```doxygen
@brief 进程组注册表中的组对象。成员列表由进程组锁保护。
```

<a id="process-groupvisitor-159a59f82"></a>
#### `GroupVisitor`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L28)

```doxygen
@brief 在进程组锁内使用的同步访问接口。回调期间借用成员。
```

<a id="process-visit-d8fddc7ba"></a>
#### `xv::process::GroupVisitor::visit`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L32)

```doxygen
@fn virtual void xv::process::GroupVisitor::visit(ProcessMembership &member) = 0
@brief 同步访问借用对象。回调持有对应的注册表锁，不能睡眠或重入该注册表。
```

<a id="process-processgroups-ded59b1a6"></a>
#### `ProcessGroups`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L40)

```doxygen
@brief 管理会话、组成员和终端关联。组注册表的单一锁保护状态变更。
```

<a id="process-initialize-3ab5f632e"></a>
#### `xv::process::ProcessGroups::initialize`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L45)

```doxygen
@fn void xv::process::ProcessGroups::initialize()
@brief 在初始会话建立前初始化组注册表及其锁。
```

<a id="process-pin-terminal-6d5a17358"></a>
#### `xv::process::ProcessGroups::pin_terminal`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L47)

```doxygen
@fn void *xv::process::ProcessGroups::pin_terminal(const ProcessMembership &caller,void *(*pin)(void *))
@brief 在组锁下对控制终端调用引用固定函数。回调只能取得原子的生命周期引用。
```

<a id="process-claim-terminal-95a9338f6"></a>
#### `xv::process::ProcessGroups::claim_terminal`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L48)

```doxygen
@fn int xv::process::ProcessGroups::claim_terminal(const ProcessMembership &caller, void *terminal)
@brief 按会话权限规则关联控制终端。成功返回 0，失败返回负值。
```

<a id="process-foreground-1672ceaa6"></a>
#### `xv::process::ProcessGroups::foreground`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L49)

```doxygen
@fn int xv::process::ProcessGroups::foreground(const ProcessMembership &caller, void *terminal)
@brief 返回匹配控制终端的前台组，不匹配时返回 -1。
```

<a id="process-set-foreground-cda09b19a"></a>
#### `xv::process::ProcessGroups::set_foreground`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L50)

```doxygen
@fn int xv::process::ProcessGroups::set_foreground(const ProcessMembership &caller, void *terminal, int group)
@brief 将会话内的目标进程组设为控制终端的前台组。
```

<a id="process-may-read-terminal-184996a67"></a>
#### `xv::process::ProcessGroups::may_read_terminal`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L51)

```doxygen
@fn bool xv::process::ProcessGroups::may_read_terminal(const ProcessMembership &caller, void *terminal)
@brief 按前台作业控制规则判断当前任务能否读取该终端。
```

<a id="process-exit-terminal-db6d057a4"></a>
#### `xv::process::ProcessGroups::exit_terminal`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L52)

```doxygen
@fn void xv::process::ProcessGroups::exit_terminal(const ProcessMembership &caller)
@brief 会话首领退出时解除其控制终端关联。
```

<a id="process-detach-terminal-b80fbded8"></a>
#### `xv::process::ProcessGroups::detach_terminal`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L53)

```doxygen
@fn void xv::process::ProcessGroups::detach_terminal(void *terminal)
@brief 移除仍指向该终端的会话关联。
```

<a id="process-visit-foreground-78b9b1527"></a>
#### `xv::process::ProcessGroups::visit_foreground`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L54)

```doxygen
@fn void xv::process::ProcessGroups::visit_foreground(void *terminal, GroupVisitor &visitor)
@brief 在组锁下同步遍历终端前台组。回调不能睡眠、获取进程锁或重入组注册表。
```

<a id="process-create-initial-965ecea34"></a>
#### `xv::process::ProcessGroups::create_initial`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L55)

```doxygen
@fn bool xv::process::ProcessGroups::create_initial(ProcessMembership &member, int pid)
@brief 用初始 PID 建立会话和进程组，登记原先未挂接的成员记录。
```

<a id="process-inherit-ddd36fe71"></a>
#### `xv::process::ProcessGroups::inherit`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L56)

```doxygen
@fn void xv::process::ProcessGroups::inherit(ProcessMembership &child, int pid, const ProcessMembership &parent)
@brief 在组锁下把已摘链的子成员加入父成员的进程组，并登记子 PID 和父 PID。父成员必须已登记。
```

<a id="process-reparent-1da33f2e1"></a>
#### `xv::process::ProcessGroups::reparent`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L57)

```doxygen
@fn void xv::process::ProcessGroups::reparent(ProcessMembership &child, int parent)
@brief 更新进程组授权判断所使用的父 PID。
```

<a id="process-did-exec-e0d535ed1"></a>
#### `xv::process::ProcessGroups::did_exec`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L58)

```doxygen
@fn void xv::process::ProcessGroups::did_exec(ProcessMembership &member)
@brief 标记进程已执行新映像，作为限制父进程后续修改其组归属的条件。
```

<a id="process-release-7a69900a6"></a>
#### `xv::process::ProcessGroups::release`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L59)

```doxygen
@fn void xv::process::ProcessGroups::release(ProcessMembership &member)
@brief 在组锁下摘除成员，清空 PID、父 PID 和 exec 标记。描述符回收前调用。
```

<a id="process-get-group-cd28f143a"></a>
#### `xv::process::ProcessGroups::get_group`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L60)

```doxygen
@fn int xv::process::ProcessGroups::get_group(const ProcessMembership &caller)
@brief 返回成员的进程组 ID。成员未登记时返回 -1。
```

<a id="process-get-session-992d3c309"></a>
#### `xv::process::ProcessGroups::get_session`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L61)

```doxygen
@fn int xv::process::ProcessGroups::get_session(const ProcessMembership &caller, int pid)
@brief 返回进程所属会话的 ID。PID 为 0 表示查询调用方，找不到会话时返回 -1。
```

<a id="process-set-group-4b473723d"></a>
#### `xv::process::ProcessGroups::set_group`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L62)

```doxygen
@fn int xv::process::ProcessGroups::set_group(ProcessMembership &caller, int pid, int group)
@brief 按父子、exec 和会话规则修改成员所属组。零 PID 选择调用方，零组号选用目标 PID。
```

<a id="process-create-session-e90183379"></a>
#### `xv::process::ProcessGroups::create_session`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L63)

```doxygen
@fn int xv::process::ProcessGroups::create_session(ProcessMembership &caller)
@brief 为符合条件的调用方建立会话及进程组。成功返回新会话 ID，失败返回 -1。
```

<a id="process-visit-group-eaddcb257"></a>
#### `xv::process::ProcessGroups::visit_group`

[源码](../../../kernel/services/process/modules/manager/groups/process_groups.cppm#L65)

```doxygen
@fn void xv::process::ProcessGroups::visit_group(const ProcessMembership &caller, int group, GroupVisitor &visitor)
@brief 持组锁遍历所选进程组。组 ID 为 0 选择调用方的组。回调不得睡眠、取进程锁或重入。
```

### `modules/manager/groups/process_membership.cppm`

<a id="process-processmembership-07b51742c"></a>
#### `ProcessMembership`

[源码](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L10)

```doxygen
@brief 存放在描述符之外的进程组成员记录。发布描述符之前绑定所属任务。
```

<a id="process-processmembership-642eb3491"></a>
#### `xv::process::ProcessMembership::ProcessMembership`

[源码](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L14)

```doxygen
@fn constexpr explicit xv::process::ProcessMembership::ProcessMembership(Process *owner = nullptr)
@brief 嵌入描述符的进程组身份与挂链记录。由进程组管理器持组锁维护。
```

<a id="process-owner-c63966852"></a>
#### `xv::process::ProcessMembership::owner`

[源码](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L19)

```doxygen
@fn inline Process *xv::process::ProcessMembership::owner() const
@brief 在进程组遍历回调期间借用此成员的描述符。回调返回后不能保留该指针。
```

<a id="process-registered-8476841d5"></a>
#### `xv::process::ProcessMembership::registered`

[源码](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L29)

```doxygen
@fn inline bool xv::process::ProcessMembership::registered() const
@brief 回收前检查成员是否仍挂在进程组中。只在调用方已完成成员摘除并排除了并发修改时读取。
```

<a id="process-bind-21c3b3930"></a>
#### `xv::process::MembershipManager::bind`

[源码](../../../kernel/services/process/modules/manager/groups/process_membership.cppm#L49)

```doxygen
@fn static void xv::process::MembershipManager::bind(TaskRecordBindings &bindings, ProcessMembership &membership, Process &process)
@brief 在发布描述符前，将尚未挂链的进程组成员记录绑定到新任务。
```

### `modules/manager/internal/api.cppm`

<a id="process-xv-process-route-4e40b53fe"></a>
#### `XV_PROCESS_ROUTE`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L27)

```doxygen
@brief 使用同一份类型化请求清单建立管理模块入口与启动绑定。完成绑定后才能调用 send。
```

<a id="process-prepare-wait-29a7c909e"></a>
#### `xv::process::internal::prepare_wait`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L89)

```doxygen
@fn void xv::process::internal::prepare_wait(void *channel, bool interruptible)
@brief 持有条件锁时登记当前任务，interruptible 指定等待是否可被信号打断。
```

<a id="process-sleep-current-95a232855"></a>
#### `xv::process::internal::sleep_current`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L90)

```doxygen
@fn void xv::process::internal::sleep_current()
@brief 释放条件锁后提交前面登记的等待。已经被唤醒的任务不会再次睡眠。
```

<a id="process-wire-poll-routes-91c06e436"></a>
#### `xv::process::internal::wire_poll_routes`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L91)

```doxygen
@fn void xv::process::internal::wire_poll_routes()
@brief 在启动装配阶段绑定 poll 句柄的创建、使用与关闭请求。
```

<a id="process-wake-one-d3b86576e"></a>
#### `xv::process::internal::wake_one`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L93)

```doxygen
@var xv::process::internal::wake_one
@brief 最多唤醒该通道上的一个普通等待者，并通知 poll 订阅。
```

<a id="process-create-poll-wait-fd05ec17f"></a>
#### `xv::process::internal::create_poll_wait`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L94)

```doxygen
@var xv::process::internal::create_poll_wait
@brief 为当前执行上下文创建作用域内的 poll 等待。
```

<a id="process-expire-timers-81df2114c"></a>
#### `xv::process::internal::expire_timers`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L95)

```doxygen
@var xv::process::internal::expire_timers
@brief 通知绝对期限不超过当前单调毫秒值的 poll 等待者。
```

<a id="process-next-timer-e3ab83522"></a>
#### `xv::process::internal::next_timer`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L96)

```doxygen
@var xv::process::internal::next_timer
@brief 返回最早绝对期限，单位为单调毫秒。没有期限时返回 ~0UL。
```

### `modules/manager/internal/routes.inc`

<a id="process-create-initial-process-935c5e4d4"></a>
#### `xv::process::internal::create_initial_process`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L1)

```doxygen
@var xv::process::internal::create_initial_process
@brief 建立初始用户进程并交给调度器。要求启动阶段已经完成管理器初始化。
```

<a id="process-reclaim-inactive-mappings-6e51bc429"></a>
#### `xv::process::internal::reclaim_inactive_mappings`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L2)

```doxygen
@var xv::process::internal::reclaim_inactive_mappings
@brief 请求内存服务回收非活动进程映射，返回累计回收页数。
```

<a id="process-fork-process-065b10cf8"></a>
#### `xv::process::internal::fork_process`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L3)

```doxygen
@var xv::process::internal::fork_process
@brief 复制调用方的地址空间、文件上下文和进程状态。父进程得到子 PID，子进程得到 0，失败返回负值。
```

<a id="process-create-thread-d9d89a8ff"></a>
#### `xv::process::internal::create_thread`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L4)

```doxygen
@var xv::process::internal::create_thread
@brief 在线程组内建立执行上下文。入口是用户指令地址，栈顶须 16 字节对齐，TLS 用于初始化线程指针。成功返回正 TID，失败返回负 errno。
```

<a id="process-join-thread-71f8fd873"></a>
#### `xv::process::internal::join_thread`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L5)

```doxygen
@var xv::process::internal::join_thread
@brief 等待同组线程退出，可把结果写到用户地址。成功返回 0，失败返回负 errno。状态写回失败时仍可重试 join。
```

<a id="process-wait-word-ea88c37e9"></a>
#### `xv::process::internal::wait_word`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L6)

```doxygen
@var xv::process::internal::wait_word
@brief 当对齐的用户字仍等于预期值时登记组内等待。期限是绝对单调毫秒，0 表示无限期。字值不符、访问失败、中断、超时或资源不足会返回对应负 errno。返回后重新检查字值。
```

<a id="process-signal-thread-69858135c"></a>
#### `xv::process::internal::signal_thread`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L7)

```doxygen
@var xv::process::internal::signal_thread
@brief 向同组线程发送信号。成功返回 0，失败返回负 errno。
```

<a id="process-wake-word-7aa107090"></a>
#### `xv::process::internal::wake_word`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L8)

```doxygen
@var xv::process::internal::wake_word
@brief 唤醒当前线程组内该对齐用户字上的等待者，最多唤醒指定数量。返回实际唤醒数，参数无效时返回负 errno。
```

<a id="process-exit-thread-322dc96a9"></a>
#### `xv::process::internal::exit_thread`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L9)

```doxygen
@var xv::process::internal::exit_thread
@brief 结束当前线程并保存 join 结果。最后一个活线程完成进程退出。
```

<a id="process-exit-process-acfe00da6"></a>
#### `xv::process::internal::exit_process`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L10)

```doxygen
@var xv::process::internal::exit_process
@brief 请求整个线程组退出，记录普通退出状态。该接口不返回。
```

<a id="process-wait-4b51160f6"></a>
#### `xv::process::internal::wait`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L11)

```doxygen
@var xv::process::internal::wait
@brief 回收任意已退出的子进程。状态地址非零时写入普通退出状态。成功返回子 PID，失败返回 -1。
```

<a id="process-waitpid-cfcd1b0df"></a>
#### `xv::process::internal::waitpid`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L12)

```doxygen
@var xv::process::internal::waitpid
@brief 按 PID 或进程组选取子进程事件，采用编码状态。支持 WNOHANG、WUNTRACED 和 WCONTINUED。
```

<a id="process-kill-92e9a5e16"></a>
#### `xv::process::internal::kill`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L13)

```doxygen
@var xv::process::internal::kill
@brief 对指定用户进程发出传统终止请求。成功返回 0，无法终止目标时返回 -1。
```

<a id="process-send-signal-f31344381"></a>
#### `xv::process::internal::send_signal`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L14)

```doxygen
@var xv::process::internal::send_signal
@brief 向进程或进程组发送标准信号。正值指 PID，0 指本组，小于 -1 指指定组。信号号为 0 时只检查目标和权限。
```

<a id="process-deliver-signals-5b4378940"></a>
#### `xv::process::internal::deliver_signals`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L15)

```doxygen
@var xv::process::internal::deliver_signals
@brief 在返回用户态前处理当前任务的停止、继续、终止和用户信号处理器。
```

<a id="process-set-signal-disposition-128a7ca62"></a>
#### `xv::process::internal::set_signal_disposition`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L16)

```doxygen
@var xv::process::internal::set_signal_disposition
@brief 更新当前进程的传统默认或忽略动作。返回旧动作，参数不受支持时返回 -1。
```

<a id="process-post-terminal-interrupt-942b33015"></a>
#### `xv::process::internal::post_terminal_interrupt`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L17)

```doxygen
@var xv::process::internal::post_terminal_interrupt
@brief 向终端前台进程组投递信号，后续处理由延迟通知路径完成。
```

<a id="process-service-signal-notifications-8c766fa97"></a>
#### `xv::process::internal::service_signal_notifications`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L18)

```doxygen
@var xv::process::internal::service_signal_notifications
@brief 在可以取得所需进程锁的位置处理延迟信号和子进程通知。
```

<a id="process-detach-terminal-2159dde15"></a>
#### `xv::process::internal::detach_terminal`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L19)

```doxygen
@var xv::process::internal::detach_terminal
@brief 移除仍指向该终端的会话关联。
```

<a id="process-pin-controlling-terminal-251da4119"></a>
#### `xv::process::internal::pin_controlling_terminal`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L20)

```doxygen
@var xv::process::internal::pin_controlling_terminal
@brief 固定调用方控制终端的生命周期。成功后通过设备服务释放引用。无终端或固定失败时返回空指针。
```

<a id="process-claim-terminal-0a528c025"></a>
#### `xv::process::internal::claim_terminal`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L21)

```doxygen
@var xv::process::internal::claim_terminal
@brief 按会话权限规则关联控制终端。成功返回 0，失败返回负值。
```

<a id="process-terminal-foreground-fa500ab4a"></a>
#### `xv::process::internal::terminal_foreground`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L22)

```doxygen
@var xv::process::internal::terminal_foreground
@brief 查询调用方控制终端的前台进程组。终端不匹配时返回负值。
```

<a id="process-set-terminal-foreground-7404cdce3"></a>
#### `xv::process::internal::set_terminal_foreground`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L23)

```doxygen
@var xv::process::internal::set_terminal_foreground
@brief 为控制终端设置前台进程组。目标组必须属于同一会话。
```

<a id="process-may-read-terminal-015c21b34"></a>
#### `xv::process::internal::may_read_terminal`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L24)

```doxygen
@var xv::process::internal::may_read_terminal
@brief 按前台作业控制规则判断当前任务能否读取该终端。
```

<a id="process-get-process-group-2380cf40b"></a>
#### `xv::process::internal::get_process_group`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L25)

```doxygen
@var xv::process::internal::get_process_group
@brief 返回当前进程的进程组 ID。
```

<a id="process-set-process-group-d1ae9d254"></a>
#### `xv::process::internal::set_process_group`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L26)

```doxygen
@var xv::process::internal::set_process_group
@brief 在会话、亲子关系与 exec 约束下修改进程组。PID 为 0 表示自身，组为 0 表示目标 PID。
```

<a id="process-get-session-4d18decd5"></a>
#### `xv::process::internal::get_session`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L27)

```doxygen
@var xv::process::internal::get_session
@brief 返回进程所属会话的 ID。PID 为 0 表示查询调用方，找不到会话时返回 -1。
```

<a id="process-create-session-46f6c01ec"></a>
#### `xv::process::internal::create_session`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L28)

```doxygen
@var xv::process::internal::create_session
@brief 为符合条件的调用方建立会话及进程组。成功返回新会话 ID，失败返回 -1。
```

<a id="process-wakeup-ff4cdd2e1"></a>
#### `xv::process::internal::wakeup`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L29)

```doxygen
@var xv::process::internal::wakeup
@brief 唤醒通道上的普通等待者，并通知该通道的 poll 订阅。
```

<a id="process-create-kernel-task-db246cec9"></a>
#### `xv::process::internal::create_kernel_task`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L30)

```doxygen
@var xv::process::internal::create_kernel_task
@brief 在启动阶段发布常驻内核任务。任务使用内核栈，在内核态运行。
```

<a id="process-dump-794bb82be"></a>
#### `xv::process::internal::dump`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L31)

```doxygen
@var xv::process::internal::dump
@brief 将已登记的进程描述符状态打印到诊断输出。
```

<a id="process-snapshot-thread-after-6845c0469"></a>
#### `xv::process::internal::snapshot_thread_after`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L32)

```doxygen
@var xv::process::internal::snapshot_thread_after
@brief 复制游标之后 TID 最小的线程快照。非零 PID 限定线程组。枚举结束时返回 false。
```

<a id="process-snapshot-after-6297d336c"></a>
#### `xv::process::internal::snapshot_after`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L33)

```doxygen
@var xv::process::internal::snapshot_after
@brief 复制游标之后 PID 最小的进程快照。枚举结束时返回 false。
```

<a id="process-inspect-exec-0a4c87895"></a>
#### `xv::process::internal::inspect_exec`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L34)

```doxygen
@var xv::process::internal::inspect_exec
@brief 按检查者权限复制目标进程的指定执行快照字段。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
```

<a id="process-inspect-files-9263e8918"></a>
#### `xv::process::internal::inspect_files`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L35)

```doxygen
@var xv::process::internal::inspect_files
@brief 按检查者权限遍历目标进程的打开文件摘要。传入空回调时只统计数量。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
```

<a id="process-prepare-exec-dc5975c08"></a>
#### `xv::process::internal::prepare_exec`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L36)

```doxygen
@var xv::process::internal::prepare_exec
@brief 预留当前线程组的 exec 转换并等待同组线程退出。失败返回 false，成功后必须调用 finish_exec 结束转换。
```

<a id="process-finish-exec-dae2567c7"></a>
#### `xv::process::internal::finish_exec`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L37)

```doxygen
@var xv::process::internal::finish_exec
@brief 结束当前线程持有的 exec 转换，在需要时把新的执行元数据发布到首领记录。
```

<a id="process-did-exec-053157f97"></a>
#### `xv::process::internal::did_exec`

[源码](../../../kernel/services/process/modules/manager/internal/routes.inc#L38)

```doxygen
@var xv::process::internal::did_exec
@brief 标记进程已执行新映像，作为限制父进程后续修改其组归属的条件。
```

### `modules/manager/process_manager.cppm`

<a id="process-processmanager-baac89911"></a>
#### `ProcessManager`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L18)

```doxygen
@brief 负责描述符生命周期、线程组、子进程等待和信号投递。由启动装配持有实例并注册内部请求。
```

<a id="process-processmanager-a439b4c91"></a>
#### `xv::process::ProcessManager::ProcessManager`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L22)

```doxygen
@fn constexpr xv::process::ProcessManager::ProcessManager(ProcessStore &store, SchedulerRequests scheduler, WaitChannels &waits, ProcessGroups &groups)
@brief 负责描述符生命周期、线程组、子进程等待和信号投递。由启动装配持有实例并注册内部请求。
```

<a id="process-initialize-a979f4b6f"></a>
#### `xv::process::ProcessManager::initialize`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L28)

```doxygen
@fn void xv::process::ProcessManager::initialize()
@brief 初始化协调器自身的 PID、亲子关系和通知状态。装配代码应先初始化存储、等待表和进程组。
```

<a id="process-create-initial-process-ccd123ba1"></a>
#### `xv::process::ProcessManager::create_initial_process`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L29)

```doxygen
@fn void xv::process::ProcessManager::create_initial_process()
@brief 建立初始用户进程并交给调度器。要求启动阶段已经完成管理器初始化。
```

<a id="process-create-kernel-task-1a38e57b6"></a>
#### `xv::process::ProcessManager::create_kernel_task`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L30)

```doxygen
@fn void xv::process::ProcessManager::create_kernel_task(const char *name, xv::routes::KernelWork work)
@brief 在启动阶段发布常驻内核任务。任务使用内核栈，在内核态运行。
```

<a id="process-kernel-task-return-515405cb0"></a>
#### `xv::process::ProcessManager::kernel_task_return`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L31)

```doxygen
@fn static void xv::process::ProcessManager::kernel_task_return()
@brief 处理常驻内核任务从入口函数意外返回的情况。
```

<a id="process-fork-process-704e1f146"></a>
#### `xv::process::ProcessManager::fork_process`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L32)

```doxygen
@fn int xv::process::ProcessManager::fork_process()
@brief 复制调用方的地址空间、文件上下文和进程状态。父进程得到子 PID，子进程得到 0，失败返回负值。
```

<a id="process-create-thread-a9be622e9"></a>
#### `xv::process::ProcessManager::create_thread`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L33)

```doxygen
@fn long xv::process::ProcessManager::create_thread(unsigned long entry, unsigned long argument, unsigned long stack, unsigned long tls)
@brief 在线程组内建立执行上下文。入口是用户指令地址，栈顶须 16 字节对齐，TLS 用于初始化线程指针。成功返回正 TID，失败返回负 errno。
@param entry 用户态入口地址。
@param argument 新线程的首个参数。
@param stack 16 字节对齐的用户栈顶。
@param tls 初始线程指针。
```

<a id="process-join-thread-0017f5477"></a>
#### `xv::process::ProcessManager::join_thread`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L35)

```doxygen
@fn int xv::process::ProcessManager::join_thread(int tid, unsigned long result)
@brief 等待同组线程退出，可把结果写到用户地址。成功返回 0，失败返回负 errno。状态写回失败时仍可重试 join。
```

<a id="process-signal-thread-195bb0fc5"></a>
#### `xv::process::ProcessManager::signal_thread`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L36)

```doxygen
@fn int xv::process::ProcessManager::signal_thread(int tid, int signal)
@brief 向同组线程发送信号。成功返回 0，失败返回负 errno。
```

<a id="process-prepare-exec-fb9357fe8"></a>
#### `xv::process::ProcessManager::prepare_exec`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L37)

```doxygen
@fn bool xv::process::ProcessManager::prepare_exec()
@brief 预留当前线程组的 exec 转换并等待同组线程退出。失败返回 false，成功后必须调用 finish_exec 结束转换。
@return 成功返回 true，并要求后续调用 finish_exec。
```

<a id="process-finish-exec-20a720e87"></a>
#### `xv::process::ProcessManager::finish_exec`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L38)

```doxygen
@fn void xv::process::ProcessManager::finish_exec()
@brief 结束当前线程持有的 exec 转换，在需要时把新的执行元数据发布到首领记录。
```

<a id="process-wait-word-d9848cd56"></a>
#### `xv::process::ProcessManager::wait_word`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L39)

```doxygen
@fn int xv::process::ProcessManager::wait_word(unsigned long address, unsigned expected, unsigned long deadline = 0)
@brief 当对齐的用户字仍等于预期值时登记组内等待。期限是绝对单调毫秒，0 表示无限期。字值不符、访问失败、中断、超时或资源不足会返回对应负 errno。返回后重新检查字值。
@param address 等待的用户字地址。
@param expected 开始等待时仍须匹配的字值。
@param deadline 绝对单调毫秒期限，0 表示无期限。
@retval -EAGAIN 登记时字值已改变。
@retval -EFAULT 无法读取该用户字。
@retval -EINTR 等待线程被终止。
@retval -ETIMEDOUT 期限内未收到匹配唤醒。
@retval -ENOMEM 无法建立等待订阅。
@return 其余情况返回 0，调用方需重新检查用户字。
```

<a id="process-wake-word-a4356860f"></a>
#### `xv::process::ProcessManager::wake_word`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L40)

```doxygen
@fn int xv::process::ProcessManager::wake_word(unsigned long address, unsigned count)
@brief 唤醒当前线程组内该对齐用户字上的等待者，最多唤醒指定数量。返回实际唤醒数，参数无效时返回负 errno。
```

<a id="process-exit-thread-9393bcc89"></a>
#### `xv::process::ProcessManager::exit_thread`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L41)

```doxygen
@fn [[noreturn]] void xv::process::ProcessManager::exit_thread(unsigned long result)
@brief 结束当前线程并保存 join 结果。最后一个活线程完成进程退出。
```

<a id="process-exit-process-05021a047"></a>
#### `xv::process::ProcessManager::exit_process`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L43)

```doxygen
@fn [[noreturn]] void xv::process::ProcessManager::exit_process(int status, int signal = 0)
@brief 请求整个线程组退出，记录普通退出状态。该接口不返回。
```

<a id="process-wait-73ee36950"></a>
#### `xv::process::ProcessManager::wait`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L44)

```doxygen
@fn int xv::process::ProcessManager::wait(unsigned long status_address)
@brief 回收任意已退出的子进程。状态地址非零时写入普通退出状态。成功返回子 PID，失败返回 -1。
```

<a id="process-waitpid-312be1ad3"></a>
#### `xv::process::ProcessManager::waitpid`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L45)

```doxygen
@fn int xv::process::ProcessManager::waitpid(int pid, unsigned long address, int options)
@brief 按 PID 或进程组选取子进程事件，采用编码状态。支持 WNOHANG、WUNTRACED 和 WCONTINUED。
```

<a id="process-kill-218e49f39"></a>
#### `xv::process::ProcessManager::kill`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L46)

```doxygen
@fn int xv::process::ProcessManager::kill(int pid)
@brief 对指定用户进程发出传统终止请求。成功返回 0，无法终止目标时返回 -1。
```

<a id="process-send-signal-c29ed4fb4"></a>
#### `xv::process::ProcessManager::send_signal`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L47)

```doxygen
@fn int xv::process::ProcessManager::send_signal(int target, int signal)
@brief 向进程或进程组发送标准信号。正值指 PID，0 指本组，小于 -1 指指定组。信号号为 0 时只检查目标和权限。
@return 成功返回 0，目标、权限或信号存在问题时返回 -1。
```

<a id="process-deliver-signals-5cd2ba7ef"></a>
#### `xv::process::ProcessManager::deliver_signals`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L48)

```doxygen
@fn void xv::process::ProcessManager::deliver_signals()
@brief 在返回用户态前处理当前任务的停止、继续、终止和用户信号处理器。
```

<a id="process-set-signal-disposition-be2ead208"></a>
#### `xv::process::ProcessManager::set_signal_disposition`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L49)

```doxygen
@fn int xv::process::ProcessManager::set_signal_disposition(int signal, int action)
@brief 更新当前进程的传统默认或忽略动作。返回旧动作，参数不受支持时返回 -1。
```

<a id="process-post-terminal-interrupt-dd5f0e327"></a>
#### `xv::process::ProcessManager::post_terminal_interrupt`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L50)

```doxygen
@fn void xv::process::ProcessManager::post_terminal_interrupt(void *terminal, int signal)
@brief 向终端前台进程组投递信号，后续处理由延迟通知路径完成。
```

<a id="process-service-signal-notifications-879a39711"></a>
#### `xv::process::ProcessManager::service_signal_notifications`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L51)

```doxygen
@fn void xv::process::ProcessManager::service_signal_notifications()
@brief 在可以取得所需进程锁的位置处理延迟信号和子进程通知。
```

<a id="process-pin-controlling-terminal-9535f8267"></a>
#### `xv::process::ProcessManager::pin_controlling_terminal`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L52)

```doxygen
@fn void *xv::process::ProcessManager::pin_controlling_terminal()
@brief 固定调用方控制终端的生命周期。成功后通过设备服务释放引用。无终端或固定失败时返回空指针。
```

<a id="process-claim-terminal-51e4e61ed"></a>
#### `xv::process::ProcessManager::claim_terminal`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L53)

```doxygen
@fn int xv::process::ProcessManager::claim_terminal(void *terminal)
@brief 按会话权限规则关联控制终端。成功返回 0，失败返回负值。
```

<a id="process-detach-terminal-c0ec69c83"></a>
#### `xv::process::ProcessManager::detach_terminal`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L54)

```doxygen
@fn void xv::process::ProcessManager::detach_terminal(void *terminal)
@brief 移除仍指向该终端的会话关联。
```

<a id="process-terminal-foreground-20ad3329d"></a>
#### `xv::process::ProcessManager::terminal_foreground`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L55)

```doxygen
@fn int xv::process::ProcessManager::terminal_foreground(void *terminal)
@brief 查询调用方控制终端的前台进程组。终端不匹配时返回负值。
```

<a id="process-set-terminal-foreground-97bdd8185"></a>
#### `xv::process::ProcessManager::set_terminal_foreground`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L56)

```doxygen
@fn int xv::process::ProcessManager::set_terminal_foreground(void *terminal, int group)
@brief 为控制终端设置前台进程组。目标组必须属于同一会话。
```

<a id="process-may-read-terminal-c025e0be6"></a>
#### `xv::process::ProcessManager::may_read_terminal`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L57)

```doxygen
@fn bool xv::process::ProcessManager::may_read_terminal(void *terminal)
@brief 按前台作业控制规则判断当前任务能否读取该终端。
```

<a id="process-wakeup-d79dd0f31"></a>
#### `xv::process::ProcessManager::wakeup`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L58)

```doxygen
@fn void xv::process::ProcessManager::wakeup(void *channel)
@brief 唤醒通道上的普通等待者，并通知该通道的 poll 订阅。
@details 普通等待任务与 poll 订阅共用同一个通道键。
```

<a id="process-dump-d06dafabc"></a>
#### `xv::process::ProcessManager::dump`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L59)

```doxygen
@fn void xv::process::ProcessManager::dump()
@brief 将已登记的进程描述符状态打印到诊断输出。
```

<a id="process-snapshot-after-a7d0637b3"></a>
#### `xv::process::ProcessManager::snapshot_after`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L60)

```doxygen
@fn bool xv::process::ProcessManager::snapshot_after(int after, ProcessInfo &result)
@brief 复制游标之后 PID 最小的进程快照。枚举结束时返回 false。
```

<a id="process-snapshot-thread-after-891e81651"></a>
#### `xv::process::ProcessManager::snapshot_thread_after`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L61)

```doxygen
@fn bool xv::process::ProcessManager::snapshot_thread_after(int after, int pid, ThreadInfo &result)
@brief 复制游标之后 TID 最小的线程快照。非零 PID 限定线程组。枚举结束时返回 false。
```

<a id="process-reclaim-inactive-mappings-389b0ff86"></a>
#### `xv::process::ProcessManager::reclaim_inactive_mappings`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L62)

```doxygen
@fn unsigned xv::process::ProcessManager::reclaim_inactive_mappings()
@brief 请求内存服务回收非活动进程映射，返回累计回收页数。
```

<a id="process-inspect-files-8d647fbfd"></a>
#### `xv::process::ProcessManager::inspect_files`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L63)

```doxygen
@fn int xv::process::ProcessManager::inspect_files(int pid, xv::fs::DescriptorVisitor visitor, void *output, unsigned inspector = ~0U)
@brief 按检查者权限遍历目标进程的打开文件摘要。传入空回调时只统计数量。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
@pre 回调在持有 fd 表锁时运行，不可睡眠或分配内存。
@return 描述符数量，失败返回负值。
```

<a id="process-inspect-exec-c930b7eb3"></a>
#### `xv::process::ProcessManager::inspect_exec`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L64)

```doxygen
@fn bool xv::process::ProcessManager::inspect_exec(int pid, ExecSnapshot::Field field, xv::fs::PageBuffer &result, unsigned inspector = ~0U)
@brief 按检查者权限复制目标进程的指定执行快照字段。显式指定检查 UID 需要 root，~0U 采用当前有效 UID。
```

<a id="process-get-process-group-3363ba3ab"></a>
#### `xv::process::ProcessManager::get_process_group`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L65)

```doxygen
@fn int xv::process::ProcessManager::get_process_group()
@brief 返回当前进程的进程组 ID。
```

<a id="process-set-process-group-15fcec6f8"></a>
#### `xv::process::ProcessManager::set_process_group`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L66)

```doxygen
@fn int xv::process::ProcessManager::set_process_group(int pid, int group)
@brief 在会话、亲子关系与 exec 约束下修改进程组。PID 为 0 表示自身，组为 0 表示目标 PID。
```

<a id="process-get-session-0a06d401e"></a>
#### `xv::process::ProcessManager::get_session`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L67)

```doxygen
@fn int xv::process::ProcessManager::get_session(int pid)
@brief 返回进程所属会话的 ID。PID 为 0 表示查询调用方，找不到会话时返回 -1。
```

<a id="process-create-session-bfa1cda5f"></a>
#### `xv::process::ProcessManager::create_session`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L68)

```doxygen
@fn int xv::process::ProcessManager::create_session()
@brief 为符合条件的调用方建立会话及进程组。成功返回新会话 ID，失败返回 -1。
```

<a id="process-did-exec-5a8c4f45d"></a>
#### `xv::process::ProcessManager::did_exec`

[源码](../../../kernel/services/process/modules/manager/process_manager.cppm#L69)

```doxygen
@fn void xv::process::ProcessManager::did_exec(Process &process)
@brief 标记进程已执行新映像，作为限制父进程后续修改其组归属的条件。
```

### `modules/manager/records/bindings.cppm`

<a id="process-token-71d90b4b1"></a>
#### `xv::process::TaskRecordManager::token`

[源码](../../../kernel/services/process/modules/manager/records/bindings.cppm#L37)

```doxygen
@fn static Token xv::process::TaskRecordManager::token(const ProcessType &process)
@brief 签发该存活描述符的类型化记录凭证。复制凭证不延长任务生命周期。
```

<a id="process-borrow-23384df10"></a>
#### `xv::process::TaskRecordManager::borrow`

[源码](../../../kernel/services/process/modules/manager/records/bindings.cppm#L43)

```doxygen
@fn static Record *xv::process::TaskRecordManager::borrow(const ProcessType &process, Token wanted)
@brief 在借用记录前核对类型化凭证和已固定的描述符。拒绝属于旧任务生命周期的凭证。
```

<a id="process-of-89c0de5e6"></a>
#### `xv::process::TaskRecordManager::of`

[源码](../../../kernel/services/process/modules/manager/records/bindings.cppm#L51)

```doxygen
@fn static Record &xv::process::TaskRecordManager::of(const ProcessType &process)
@brief 从已固定描述符的固定槽位借用记录。该路径无需分配、加锁或查询注册表。
```

<a id="process-attach-895ca7ae9"></a>
#### `xv::process::TaskRecordManager::attach`

[源码](../../../kernel/services/process/modules/manager/records/bindings.cppm#L31)

```doxygen
@fn static void xv::process::TaskRecordManager::attach(TaskRecordBindings &bindings, Record &record)
@brief 把未发布任务的记录连接到管理器存储。记录必须在任务使用期间保持有效。
```

### `modules/manager/storage/paged_process_store.cppm`

<a id="process-pagedprocessstore-8ee4f9be1"></a>
#### `PagedProcessStore`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L26)

```doxygen
@brief 使用 slab 后备存储与正 ID 索引，在稳定节点内保存描述符、亲子记录及预留 poll 位置。
```

<a id="process-pagedprocessstore-36d7dccfe"></a>
#### `xv::process::PagedProcessStore::PagedProcessStore`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L30)

```doxygen
@fn constexpr xv::process::PagedProcessStore::PagedProcessStore() = default
@brief 使用 slab 后备存储与正 ID 索引，在稳定节点内保存描述符、亲子记录及预留 poll 位置。
```

<a id="process-name-e0c84c233"></a>
#### `xv::process::PagedProcessStore::name`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L32)

```doxygen
@fn const char *xv::process::PagedProcessStore::name() const override
@brief 返回实现提供的静态名称。调用方借用字符串，无需释放。
```

<a id="process-initialize-c6e57bdb3"></a>
#### `xv::process::PagedProcessStore::initialize`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L37)

```doxygen
@fn void xv::process::PagedProcessStore::initialize() override
@brief 初始化 slab 对象缓存与描述符注册表，随后才允许分配或查找。
```

<a id="process-allocate-2089abdd7"></a>
#### `xv::process::PagedProcessStore::allocate`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L38)

```doxygen
@fn Process *xv::process::PagedProcessStore::allocate(int pid = 0) override
@brief 分配非负标识对应的描述符。成功时返回持有进程锁的描述符，失败返回空指针。
```

<a id="process-allocate-kernel-execution-552705f57"></a>
#### `xv::process::PagedProcessStore::allocate_kernel_execution`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L39)

```doxygen
@fn Process *xv::process::PagedProcessStore::allocate_kernel_execution(int task_id) override
@brief 分配负标识对应的内核任务描述符。成功时由调用方接管进程锁。
```

<a id="process-release-567a0d992"></a>
#### `xv::process::PagedProcessStore::release`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L40)

```doxygen
@fn void xv::process::PagedProcessStore::release(Process *process) override
@brief 从注册表摘除已退役描述符并归还存储。消费调用方持有的进程锁，返回后指针失效。
```

<a id="process-find-9ba4ab416"></a>
#### `xv::process::PagedProcessStore::find`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L41)

```doxygen
@fn Process *xv::process::PagedProcessStore::find(ProcessPredicate &predicate) override
@brief 按谓词找第一个匹配的描述符。成功返回带进程锁的描述符，调用方解锁。
```

<a id="process-find-pid-6dab1bac2"></a>
#### `xv::process::PagedProcessStore::find_pid`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L42)

```doxygen
@fn Process *xv::process::PagedProcessStore::find_pid(int pid) override
@brief 以正任务 ID 查询。成功返回带进程锁的描述符，无记录返回空指针。
```

<a id="process-visit-ad9f10df4"></a>
#### `xv::process::PagedProcessStore::visit`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L44)

```doxygen
@fn void xv::process::PagedProcessStore::visit(ProcessVisitor &visitor) override
@brief 同步访问借用对象。回调持有对应的注册表锁，不能睡眠或重入该注册表。
```

<a id="process-family-record-e13dd12b1"></a>
#### `xv::process::PagedProcessStore::family_record`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L45)

```doxygen
@fn FamilyRecord &xv::process::PagedProcessStore::family_record(Process &process) override
@brief 借用描述符对应的稳定亲子关系记录。读写须遵守亲子关系管理器的锁规则。
```

<a id="process-count-2a13dc253"></a>
#### `xv::process::PagedProcessStore::count`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L46)

```doxygen
@fn unsigned long xv::process::PagedProcessStore::count() const override
@brief 返回注册表中描述符数量的同步快照。
```

<a id="process-find_token-57a41bc4e"></a>
#### `xv::process::PagedProcessStore::find_token`

[源码](../../../kernel/services/process/modules/manager/storage/paged_process_store.cppm#L43)

```doxygen
@fn Process *xv::process::PagedProcessStore::find_token(ProcessToken token) override
@brief 查询并锁定仍存活的描述符，再核对凭证序号。正任务 ID 使用现有 PID 索引。
```

### `modules/manager/storage/platform.cppm`

<a id="process-create-scheduling-task-a5aa631bc"></a>
#### `xv::process::detail::create_scheduling_task`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L8)

```doxygen
@fn xv::scheduling::Task *xv::process::detail::create_scheduling_task(xv::scheduling::Execution)
@brief 向调度器登记执行回调并取得任务句柄。分配失败返回空指针。
```

<a id="process-destroy-scheduling-task-fc61d9f0a"></a>
#### `xv::process::detail::destroy_scheduling_task`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L9)

```doxygen
@fn void xv::process::detail::destroy_scheduling_task(xv::scheduling::Task &)
@brief 在执行所有权解除后回收调度任务。
```

<a id="process-scheduling-task-retirable-5ebc5522a"></a>
#### `xv::process::detail::scheduling_task_retirable`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L10)

```doxygen
@fn bool xv::process::detail::scheduling_task_retirable(const xv::scheduling::Task &)
@brief 检查调度器是否已经释放该任务的执行所有权。
```

<a id="process-arm-deadline-timer-ab4e82d5e"></a>
#### `xv::process::detail::arm_deadline_timer`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L11)

```doxygen
@fn void xv::process::detail::arm_deadline_timer(unsigned long milliseconds)
@brief 按绝对单调毫秒期限设置定时器，~0UL 表示没有待设置的期限。
```

<a id="process-synchronize-kernel-mappings-41b310a19"></a>
#### `xv::process::detail::synchronize_kernel_mappings`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L12)

```doxygen
@fn void xv::process::detail::synchronize_kernel_mappings()
@brief 刷新本地内核地址翻译，以便安全访问可能复用的内核栈地址。
```

<a id="process-initialize-process-objects-7d233fbcf"></a>
#### `xv::process::detail::initialize_process_objects`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L13)

```doxygen
@fn void xv::process::detail::initialize_process_objects(unsigned long bytes, unsigned long alignment)
@brief 按指定大小和对齐方式建立描述符对象缓存。
```

<a id="process-allocate-process-object-caa4a1fb9"></a>
#### `xv::process::detail::allocate_process_object`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L14)

```doxygen
@fn void *xv::process::detail::allocate_process_object()
@brief 从已初始化的描述符缓存分配后备对象。失败返回空指针。
```

<a id="process-free-process-object-9ac05fbc4"></a>
#### `xv::process::detail::free_process_object`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L15)

```doxygen
@fn void xv::process::detail::free_process_object(void *object)
@brief 对象内容析构后将描述符的后备对象归还缓存。
```

<a id="process-allocate-process-page-1bc0ba0dd"></a>
#### `xv::process::detail::allocate_process_page`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L16)

```doxygen
@fn void *xv::process::detail::allocate_process_page()
@brief 为进程内部数据分配一页内存，失败返回空指针。
```

<a id="process-free-process-page-8ef1db666"></a>
#### `xv::process::detail::free_process_page`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L17)

```doxygen
@fn void xv::process::detail::free_process_page(void *page)
@brief 释放此前为进程内部数据分配的页。
```

<a id="process-allocate-kernel-stack-4d439cafa"></a>
#### `xv::process::detail::allocate_kernel_stack`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L18)

```doxygen
@fn unsigned long xv::process::detail::allocate_kernel_stack()
@brief 向内存服务分配内核栈并返回基址。失败返回 0。
```

<a id="process-free-kernel-stack-f09475edb"></a>
#### `xv::process::detail::free_kernel_stack`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L19)

```doxygen
@fn void xv::process::detail::free_kernel_stack(unsigned long address)
@brief 在所有执行路径离开内核栈后，按基址将其交还内存服务。
```

<a id="process-storage-fail-13d95207b"></a>
#### `xv::process::detail::storage_fail`

[源码](../../../kernel/services/process/modules/manager/storage/platform.cppm#L20)

```doxygen
@fn void xv::process::detail::storage_fail(const char *message)
@brief 报告无法恢复的存储不变量错误并停止内核。
```

### `modules/manager/storage/process_store.cppm`

<a id="process-processvisitor-bb508364e"></a>
#### `ProcessVisitor`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L12)

```doxygen
@brief 在存储注册表锁内同步遍历描述符的回调接口。
```

<a id="process-visit-7ac2c69bd"></a>
#### `xv::process::ProcessVisitor::visit`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L16)

```doxygen
@fn virtual void xv::process::ProcessVisitor::visit(Process &process) = 0
@brief 消费一次同步遍历回调。当前描述符由进程锁保护，回调不得睡眠或重入注册表。
```

<a id="process-processpredicate-eb31b6988"></a>
#### `ProcessPredicate`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L23)

```doxygen
@brief 在存储扫描期间以借用的已锁描述符判断是否匹配的回调接口。
```

<a id="process-matches-b5a85ac15"></a>
#### `xv::process::ProcessPredicate::matches`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L27)

```doxygen
@fn virtual bool xv::process::ProcessPredicate::matches(Process &process) = 0
@brief 在存储锁与进程锁下判定当前描述符是否匹配。回调不能睡眠、解锁或重入存储。
```

<a id="process-processstore-8898d9d3b"></a>
#### `ProcessStore`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L37)

```doxygen
@brief 稳定描述符的抽象存储契约。成功分配或查询时将持有的进程锁移交给调用方。
```

<a id="process-name-b9225ca5c"></a>
#### `xv::process::ProcessStore::name`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L41)

```doxygen
@fn virtual const char *xv::process::ProcessStore::name() const = 0
@brief 返回实现提供的静态名称。调用方借用字符串，无需释放。
```

<a id="process-initialize-49477b30d"></a>
#### `xv::process::ProcessStore::initialize`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L42)

```doxygen
@fn virtual void xv::process::ProcessStore::initialize() = 0
@brief 在第一次分配或查询描述符前初始化存储。
```

<a id="process-allocate-6fa43150a"></a>
#### `xv::process::ProcessStore::allocate`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L43)

```doxygen
@fn virtual Process *xv::process::ProcessStore::allocate(int pid = 0) = 0
@brief 分配非负标识对应的描述符。成功时返回持有进程锁的描述符，失败返回空指针。
```

<a id="process-allocate-kernel-execution-480bca82c"></a>
#### `xv::process::ProcessStore::allocate_kernel_execution`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L44)

```doxygen
@fn virtual Process *xv::process::ProcessStore::allocate_kernel_execution(int task_id) = 0
@brief 分配负标识对应的内核任务描述符。成功时由调用方接管进程锁。
```

<a id="process-release-aac0acb83"></a>
#### `xv::process::ProcessStore::release`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L45)

```doxygen
@fn virtual void xv::process::ProcessStore::release(Process *process) = 0
@brief 回收已解除执行和资源所有权的描述符。消费调用方持有的进程锁，返回后描述符指针失效。
```

<a id="process-find-63e3cfe5a"></a>
#### `xv::process::ProcessStore::find`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L46)

```doxygen
@fn virtual Process *xv::process::ProcessStore::find(ProcessPredicate &predicate) = 0
@brief 按谓词找第一个匹配的描述符。成功返回带进程锁的描述符，调用方解锁。
```

<a id="process-find-pid-6610780fe"></a>
#### `xv::process::ProcessStore::find_pid`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L47)

```doxygen
@fn virtual Process *xv::process::ProcessStore::find_pid(int pid) = 0
@brief 以正任务 ID 查询。成功返回带进程锁的描述符，无记录返回空指针。
```

<a id="process-visit-c72d2ca81"></a>
#### `xv::process::ProcessStore::visit`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L49)

```doxygen
@fn virtual void xv::process::ProcessStore::visit(ProcessVisitor &visitor) = 0
@brief 在注册表与当前描述符锁下遍历注册项。回调不得睡眠、释放描述符锁或重入注册表。
```

<a id="process-family-record-5860c0654"></a>
#### `xv::process::ProcessStore::family_record`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L50)

```doxygen
@fn virtual FamilyRecord &xv::process::ProcessStore::family_record(Process &process) = 0
@brief 借用描述符对应的稳定亲子关系记录。读写须遵守亲子关系管理器的锁规则。
```

<a id="process-count-3fbe049cd"></a>
#### `xv::process::ProcessStore::count`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L51)

```doxygen
@fn virtual unsigned long xv::process::ProcessStore::count() const = 0
@brief 返回注册表中描述符数量的同步快照。
```

<a id="process-construct-4c5b85380"></a>
#### `xv::process::ProcessStore::prepare`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L57)

```doxygen
@fn static void xv::process::ProcessStore::prepare(Process &process, ProcessToken token)
@brief 初始化描述符的任务凭证和初始生命周期状态，并将持有进程锁的描述符交给调用者。
```

<a id="process-has-pid-8bc24c83f"></a>
#### `xv::process::ProcessStore::has_pid`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L58)

```doxygen
@fn static bool xv::process::ProcessStore::has_pid(const Process &process, int pid)
@brief 复核该描述符尚在使用且 ID 与查询目标一致。
```

<a id="process-destroy-abc54eb99"></a>
#### `xv::process::ProcessStore::destroy_scheduling_task`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L59)

```doxygen
@fn static void xv::process::ProcessStore::destroy_scheduling_task(Process &process)
@brief 销毁已退役描述符对应的调度任务。进程存储负责销毁描述符及其记录。
```

<a id="process-lock-585196951"></a>
#### `xv::process::ProcessStore::lock`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L60)

```doxygen
@fn static void xv::process::ProcessStore::lock(Process &process)
@brief 取得描述符的进程锁。
```

<a id="process-unlock-334f22830"></a>
#### `xv::process::ProcessStore::unlock`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L61)

```doxygen
@fn static void xv::process::ProcessStore::unlock(Process &process)
@brief 释放描述符的进程锁。
```

<a id="process-retire-b77d31037"></a>
#### `xv::process::ProcessStore::retire`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L62)

```doxygen
@fn static void xv::process::ProcessStore::retire(Process &process, const FamilyRecord &family)
@brief 检查调度、进程组、亲子关系和等待注册已解除，然后标记描述符未使用并释放进程锁。
```

<a id="process-registered-6b8178849"></a>
#### `xv::process::ProcessStore::registered`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L63)

```doxygen
@fn static bool xv::process::ProcessStore::registered(const Process &process)
@brief 检查描述符是否仍登记在普通睡眠通道上。回收前必须清除此关系。
```

<a id="process-set-stack-48e2d8e1b"></a>
#### `xv::process::ProcessStore::set_stack`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L64)

```doxygen
@fn static void xv::process::ProcessStore::set_stack(Process &process, unsigned long address)
@brief 为描述符记录已分配的内核栈基址。
```

<a id="process-find_token-5333f2938"></a>
#### `xv::process::ProcessStore::find_token`

[源码](../../../kernel/services/process/modules/manager/storage/process_store.cppm#L48)

```doxygen
@fn virtual Process *xv::process::ProcessStore::find_token(ProcessToken token) = 0
@brief 把持久凭证解析为仍存活且持有进程锁的描述符。任务退役后返回空指针，即使任务 ID 或存储地址已重用。
```

### `modules/manager/threads/thread_records.cppm`

<a id="process-processresources-cd709f564"></a>
#### `ProcessResources`

[源码](../../../kernel/services/process/modules/manager/threads/thread_records.cppm#L17)

```doxygen
@brief 同一用户线程组共享的资源与组级转换状态，由管理器协调最终释放。
```

### `modules/manager/wait/wait_channels.cppm`

<a id="process-waitchannels-5f3cdda76"></a>
#### `WaitChannels`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L13)

```doxygen
@brief 维护普通等待和 poll 订阅以及期限队列。通道是不透明键，由调用方负责保持其生命周期。
```

<a id="process-waitchannels-4cde6eeba"></a>
#### `xv::process::WaitChannels::WaitChannels`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L17)

```doxygen
@fn constexpr explicit xv::process::WaitChannels::WaitChannels(SchedulerRequests scheduler)
@brief 维护普通等待和 poll 订阅以及期限队列。通道是不透明键，由调用方负责保持其生命周期。
```

<a id="process-initialize-a7213f9b6"></a>
#### `xv::process::WaitChannels::initialize`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L21)

```doxygen
@fn void xv::process::WaitChannels::initialize()
@brief 初始化普通等待桶和 poll 期限队列的锁。首次登记之前调用。
```

<a id="process-prepare-c74d404d4"></a>
#### `xv::process::WaitChannels::prepare`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L22)

```doxygen
@fn void xv::process::WaitChannels::prepare(Process &process, void *channel, bool interruptible = false)
@brief 替换任务此前的通道登记，为非空通道准备等待。检查条件和登记期间持有外部条件锁。
```

<a id="process-cancel-fc8ad64de"></a>
#### `xv::process::WaitChannels::cancel`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L23)

```doxygen
@fn void xv::process::WaitChannels::cancel(Process &process)
@brief 如果任务仍已登记在通道上，移除旧登记。调用方不得已经持有其进程锁。
```

<a id="process-sleep-c842a85dc"></a>
#### `xv::process::WaitChannels::sleep`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L24)

```doxygen
@fn void xv::process::WaitChannels::sleep(Process &process)
@brief 释放外部条件锁后挂起当前任务。若登记已被唤醒路径清除，立即返回。
```

<a id="process-wake-8380e2250"></a>
#### `xv::process::WaitChannels::wake`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L25)

```doxygen
@fn void xv::process::WaitChannels::wake(void *channel, bool one_process = false)
@brief 唤醒同一通道的普通等待者并通知 poll 订阅。one_process 仅限制普通等待者的数量。
```

<a id="process-subscribe-8951a8012"></a>
#### `xv::process::WaitChannels::subscribe`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L26)

```doxygen
@fn void xv::process::WaitChannels::subscribe(PollEntry &entry, void *channel)
@brief 将 poll 项挂到指定通道。取消订阅前，订阅对象和所属等待对象必须有效。
```

<a id="process-unsubscribe-53c6bb99c"></a>
#### `xv::process::WaitChannels::unsubscribe`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L27)

```doxygen
@fn void xv::process::WaitChannels::unsubscribe(PollEntry &entry)
@brief 解除 poll 订阅，后续该通道通知不再访问此项。
```

<a id="process-arm-timer-b3d995798"></a>
#### `xv::process::WaitChannels::arm_timer`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L28)

```doxygen
@fn void xv::process::WaitChannels::arm_timer(PollWait &wait, unsigned long deadline)
@brief 按绝对单调毫秒值设置或替换 poll 期限。
```

<a id="process-remove-timer-f91f2619e"></a>
#### `xv::process::WaitChannels::remove_timer`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L29)

```doxygen
@fn void xv::process::WaitChannels::remove_timer(PollWait &wait)
@brief 取消 poll 期限并更新最近期限缓存。
```

<a id="process-expire-timers-64d3c5f17"></a>
#### `xv::process::WaitChannels::expire_timers`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L30)

```doxygen
@fn void xv::process::WaitChannels::expire_timers(unsigned long milliseconds)
@brief 通知绝对期限不超过当前单调毫秒值的 poll 等待者。
```

<a id="process-next-timer-315f7e5b9"></a>
#### `xv::process::WaitChannels::next_timer`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L31)

```doxygen
@fn unsigned long xv::process::WaitChannels::next_timer()
@brief 返回最早绝对期限，单位为单调毫秒。没有期限时返回 ~0UL。
```

<a id="process-wait-channels-831186f9f"></a>
#### `xv::process::wait_channels`

[源码](../../../kernel/services/process/modules/manager/wait/wait_channels.cppm#L59)

```doxygen
@fn WaitChannels &xv::process::wait_channels()
@brief 借用由进程服务装配持有的等待通道注册表。
```

## 信号

### `modules/signals/pending.cppm`

<a id="process-supported-signal-d5bd4c0fd"></a>
#### `xv::process::supported_signal`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L9)

```doxygen
@fn inline constexpr bool xv::process::supported_signal(int signal)
@brief 检查给定信号号是否属于本内核实现的标准信号。
```

<a id="process-pendingsignals-c884d0f7d"></a>
#### `PendingSignals`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L20)

```doxygen
@brief 管理线程待处理位和共享信号动作。标准信号合并，动作表与组成员关系通过表锁保护。
```

<a id="process-supportedmask-2066e0776"></a>
#### `SupportedMask`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L24)

```doxygen
@brief 本内核支持的标准信号位集合。
```

<a id="process-unmaskable-6e8690962"></a>
#### `Unmaskable`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L29)

```doxygen
@brief 任何阻塞掩码都无法屏蔽的信号集合。
```

<a id="process-action-931cc7ed2"></a>
#### `Action`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L31)

```doxygen
@brief 一个信号的用户处理器、掩码、行为标记与返回跳板。
```

<a id="process-dispositions-bf00bc941"></a>
#### `Dispositions`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L39)

```doxygen
@brief 共享信号动作表、组级待处理位和活动线程集合，由表锁保护。
```

<a id="process-pendingsignals-3cdf34316"></a>
#### `xv::process::PendingSignals::PendingSignals`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L49)

```doxygen
@fn constexpr xv::process::PendingSignals::PendingSignals() = default
@brief 管理线程待处理位和共享信号动作。标准信号合并，动作表与组成员关系通过表锁保护。
```

<a id="process-post-3839882af"></a>
#### `xv::process::PendingSignals::post`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L53)

```doxygen
@fn inline bool xv::process::PendingSignals::post(int signal)
@brief 投递线程定向信号。标准信号合并，停止和继续会清理冲突的待处理位。不支持的信号返回 false。
```

<a id="process-pending-1c5d2e0bc"></a>
#### `xv::process::PendingSignals::pending`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L84)

```doxygen
@fn inline unsigned xv::process::PendingSignals::pending() const
@brief 返回去掉已忽略信号后的线程待处理位，其中仍包含被阻塞的信号。
```

<a id="process-post-process-8d1e74f3f"></a>
#### `xv::process::PendingSignals::post_process`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L90)

```doxygen
@fn inline bool xv::process::PendingSignals::post_process(int signal, bool queue = true)
@brief 应用组级停止或继续副作用。queue 为 false 时仅执行作业控制变更，不登记新的信号位。
```

<a id="process-process-pending-ff41764a5"></a>
#### `xv::process::PendingSignals::process_pending`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L141)

```doxygen
@fn inline unsigned xv::process::PendingSignals::process_pending() const
@brief 返回还没有被可接收线程领取的组定向信号位。
```

<a id="process-group-stop-signal-4c7cbd80a"></a>
#### `xv::process::PendingSignals::group_stop_signal`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L146)

```doxygen
@fn inline int xv::process::PendingSignals::group_stop_signal() const
@brief 返回已发布的组停止信号，当前无组停止时返回 0。
```

<a id="process-request-group-stop-a7691f4b0"></a>
#### `xv::process::PendingSignals::request_group_stop`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L151)

```doxygen
@fn inline void xv::process::PendingSignals::request_group_stop(int signal)
@brief 当存在可交付的默认停止信号且没有活动组停止时，发布组停止。
```

<a id="process-deactivate-df782928e"></a>
#### `xv::process::PendingSignals::deactivate`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L167)

```doxygen
@fn inline bool xv::process::PendingSignals::deactivate()
@brief 从组级信号选择中排除本线程，将尚未交付的已领取组信号重新排队。返回是否发生重排。
```

<a id="process-clear-resume-0b0285a19"></a>
#### `xv::process::PendingSignals::clear_resume`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L181)

```doxygen
@fn inline void xv::process::PendingSignals::clear_resume()
@brief 清除独立于待处理信号位的继续通知。
```

<a id="process-disposition-c751b18ad"></a>
#### `xv::process::PendingSignals::disposition`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L187)

```doxygen
@fn inline int xv::process::PendingSignals::disposition(int signal, int action)
@brief 设置传统的默认或忽略动作。返回旧动作，无效操作返回 -1。
```

<a id="process-inherit-dispositions-4b1108956"></a>
#### `xv::process::PendingSignals::inherit_dispositions`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L201)

```doxygen
@fn inline void xv::process::PendingSignals::inherit_dispositions(const PendingSignals &parent)
@brief 为新进程复制父进程的信号动作和线程掩码。未交付的信号不继承。
```

<a id="process-share-dispositions-c11af2c34"></a>
#### `xv::process::PendingSignals::share_dispositions`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L224)

```doxygen
@fn inline void xv::process::PendingSignals::share_dispositions(PendingSignals &parent)
@brief 让新线程链接父线程组的共享动作表并复制掩码。共享成员必须先于表所有者摘除。
```

<a id="process-mask-bca6682ea"></a>
#### `xv::process::PendingSignals::mask`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L246)

```doxygen
@fn inline unsigned xv::process::PendingSignals::mask() const
@brief 返回线程阻塞掩码。
```

<a id="process-handled-7f27e7644"></a>
#### `xv::process::PendingSignals::handled`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L251)

```doxygen
@fn inline unsigned xv::process::PendingSignals::handled() const
@brief 返回已安装用户处理器的信号掩码。
```

<a id="process-set-mask-87934800e"></a>
#### `xv::process::PendingSignals::set_mask`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L256)

```doxygen
@fn inline void xv::process::PendingSignals::set_mask(unsigned value)
@brief 替换线程的阻塞掩码，过滤不支持的信号并去掉 SIGKILL 和 SIGSTOP。
```

<a id="process-deliverable-70624b4a7"></a>
#### `xv::process::PendingSignals::deliverable`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L261)

```doxygen
@fn inline unsigned xv::process::PendingSignals::deliverable() const
@brief 返回当前线程待处理且未被阻塞的信号位。
```

<a id="process-interrupting-2093b0e2a"></a>
#### `xv::process::PendingSignals::interrupting`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L266)

```doxygen
@fn inline bool xv::process::PendingSignals::interrupting() const
@brief 检查是否有能够打断任务的终止、停止或已捕获信号。该检查可能领取组待处理信号。
```

<a id="process-caught-signal-13c560e36"></a>
#### `xv::process::PendingSignals::caught_signal`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L271)

```doxygen
@fn inline int xv::process::PendingSignals::caught_signal() const
@brief 查询可交付的已捕获信号。没有匹配时返回 0。查询可以领取组信号，但不会消耗交付事件。
```

<a id="process-continuing-d5d3c22e5"></a>
#### `xv::process::PendingSignals::continuing`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L280)

```doxygen
@fn inline bool xv::process::PendingSignals::continuing() const
@brief 检查是否有 SIGCONT 或独立继续通知等待读取。
```

<a id="process-consume-cfc6c9356"></a>
#### `xv::process::PendingSignals::consume`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L286)

```doxygen
@fn inline void xv::process::PendingSignals::consume(int signal)
@brief 清除已验证信号的待处理位及对应领取标记。
```

<a id="process-action-428d0d7de"></a>
#### `xv::process::PendingSignals::action`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L293)

```doxygen
@fn inline Action xv::process::PendingSignals::action(int signal, unsigned long *generation = nullptr) const
@brief 在动作表锁下复制所选动作，可同时返回版本号以支持条件更新。
```

<a id="process-set-action-9e423b329"></a>
#### `xv::process::PendingSignals::set_action`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L304)

```doxygen
@fn inline void xv::process::PendingSignals::set_action(int signal, Action value)
@brief 为调用方已验证的信号安装动作。调用方负责系统调用层的限制检查。
```

<a id="process-set-action-if-6cc5e4813"></a>
#### `xv::process::PendingSignals::set_action_if`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L310)

```doxygen
@fn inline bool xv::process::PendingSignals::set_action_if(int signal, Action value, unsigned long generation)
@brief 仅当动作表版本号仍一致时安装动作。检测到并发更新时返回 false。
```

<a id="process-take-handler-869b6f7c2"></a>
#### `xv::process::PendingSignals::take_handler`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L322)

```doxygen
@fn inline bool xv::process::PendingSignals::take_handler(int &signal, Action &action)
@brief 消耗一个可交付的已捕获信号并复制动作。不存在时返回 false。一次性处理器会在同一锁下重置。
```

<a id="process-on-exec-34fb7bba7"></a>
#### `xv::process::PendingSignals::on_exec`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L343)

```doxygen
@fn inline void xv::process::PendingSignals::on_exec()
@brief 提交新映像后恢复已捕获信号的默认动作，保留忽略动作。
```

<a id="process-terminating-signal-1bb8ba436"></a>
#### `xv::process::PendingSignals::terminating_signal`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L357)

```doxygen
@fn inline int xv::process::PendingSignals::terminating_signal() const
@brief 查询可交付的默认致命信号，没有时返回 0。查询可能领取组信号。
```

<a id="process-stopmask-19c57f020"></a>
#### `StopMask`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L402)

```doxygen
@brief 参与作业控制停止协议的信号集合。
```

<a id="process-stopping-signal-c63f06a8a"></a>
#### `xv::process::PendingSignals::stopping_signal`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L405)

```doxygen
@fn inline int xv::process::PendingSignals::stopping_signal() const
@brief 查询活动组停止或可交付的默认停止信号，没有时返回 0。
```

<a id="process-consume-continue-f50c332af"></a>
#### `xv::process::PendingSignals::consume_continue`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L430)

```doxygen
@fn inline void xv::process::PendingSignals::consume_continue()
@brief 清除独立继续通知和待处理的 SIGCONT 位。
```

<a id="process-take-stop-b8ca66284"></a>
#### `xv::process::PendingSignals::take_stop`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L436)

```doxygen
@fn inline int xv::process::PendingSignals::take_stop()
@brief 返回当前组停止信号，或消耗一个匹配的线程停止信号。都不存在时返回 0。
```

<a id="process-reset-4c52dda8d"></a>
#### `xv::process::PendingSignals::reset`

[源码](../../../kernel/services/process/modules/signals/pending.cppm#L467)

```doxygen
@fn inline void xv::process::PendingSignals::reset()
@brief 拆除共享动作表链接并清空本地信号状态。仅在发布前或退役后调用；动作表所有者须等到其他成员离开。
```

## 任务记录操作接口

<a id="process-manager-process-id-9c3920097"></a>
#### `xv::process::internal::process_id`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L31)

```doxygen
@fn int xv::process::internal::process_id(const Process &process)
@brief 返回线程组 PID。组尚未建立时使用有效的线程 ID。
```

<a id="process-manager-group-leader-f0b6ecf25"></a>
#### `xv::process::internal::group_leader`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L32)

```doxygen
@fn Process & xv::process::internal::group_leader(Process &process)
@brief 借用当前线程组组长。组尚未建立时返回调用者任务。
```

<a id="process-manager-threaded-group-cedc85a7e"></a>
#### `xv::process::internal::threaded_group`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L33)

```doxygen
@fn bool xv::process::internal::threaded_group(const Process &process)
@brief 以 acquire 语义读取线程组是否已进入多线程模式。
```

<a id="process-manager-group-exit-requested-072335b9d"></a>
#### `xv::process::internal::group_exit_requested`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L34)

```doxygen
@fn bool xv::process::internal::group_exit_requested(const Process &process)
@brief 以 acquire 语义检查是否已经发布整组退出请求。
```

<a id="process-manager-exec-stopped-a5be22c78"></a>
#### `xv::process::internal::exec_stopped`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L35)

```doxygen
@fn bool xv::process::internal::exec_stopped(const Process &process)
@brief 检查另一个线程是否已独占该组的 exec 操作。
```

<a id="process-manager-request-group-exit-3b1f02465"></a>
#### `xv::process::internal::request_group_exit`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L36)

```doxygen
@fn void xv::process::internal::request_group_exit(Process &process, int status, int signal)
@brief 发布多线程组的退出状态和信号。最先发布的请求生效。
```

<a id="process-manager-user-address-space-d3da3b820"></a>
#### `xv::process::internal::user_address_space`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L39)

```doxygen
@fn xv::memory::AddressSpace * xv::process::internal::user_address_space(const Process &process)
@brief 借用进程的用户地址空间。资源未建立时返回空。
```

<a id="process-manager-credential-snapshot-05fb55fe3"></a>
#### `xv::process::internal::credential_snapshot`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L40)

```doxygen
@fn xv::process_abi::CredentialState xv::process::internal::credential_snapshot(const Process &process)
@brief 读取凭据值快照。进程资源未建立时返回默认值。
```

<a id="process-manager-file-context-2278f7771"></a>
#### `xv::process::internal::file_context`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L47)

```doxygen
@fn xv::fs::ProcessFiles & xv::process::internal::file_context(Process &process)
@brief 借用已初始化进程由 FS 持有的文件上下文。
```

<a id="process-manager-mark-filesystem-worker-b8f7cd473"></a>
#### `xv::process::internal::mark_filesystem_worker`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L50)

```doxygen
@fn void xv::process::internal::mark_filesystem_worker(Process &process)
@brief 将任务标记为文件系统工作任务。
```

<a id="process-manager-filesystem-worker-dae22dc9d"></a>
#### `xv::process::internal::filesystem_worker`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L51)

```doxygen
@fn bool xv::process::internal::filesystem_worker(const Process &process)
@brief 查询文件系统工作任务标记。
```

<a id="process-manager-scheduling-task-0c138db3f"></a>
#### `xv::process::internal::scheduling_task`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L53)

```doxygen
@fn xv::scheduling::Task * xv::process::internal::scheduling_task(const Process &process)
@brief 借用进程对应的调度器任务。调用者保护任务生命周期。
```

<a id="process-manager-kernel-stack-cf3a05a36"></a>
#### `xv::process::internal::kernel_stack`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L54)

```doxygen
@fn unsigned long xv::process::internal::kernel_stack(const Process &process)
@brief 返回任务的内核栈起始虚拟地址。
```

<a id="process-manager-trap-frame-address-294198110"></a>
#### `xv::process::internal::trap_frame_address`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L55)

```doxygen
@fn unsigned long xv::process::internal::trap_frame_address(const Process &process)
@brief 根据当前线程槽位返回用户映射中的陷阱帧地址。
```

<a id="process-manager-registers-5bb49da24"></a>
#### `xv::process::internal::registers`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L56)

```doxygen
@fn TrapFrame * xv::process::internal::registers(Process &process)
@brief 借用任务的陷阱帧。寄存器修改遵循执行侧的锁约定。
```

<a id="process-manager-switch-context-2581914e1"></a>
#### `xv::process::internal::switch_context`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L57)

```doxygen
@fn Context & xv::process::internal::switch_context(Process &process)
@brief 借用用于切换的内核上下文。调用者持有参与切换的任务锁。
```

<a id="process-manager-begin-cpu-accounting-b1048dc56"></a>
#### `xv::process::internal::begin_cpu_accounting`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L58)

```doxygen
@fn void xv::process::internal::begin_cpu_accounting(Process &process, unsigned long ticks)
@brief 在调度派发开始时记录计时起点。调用者持有任务锁。
```

<a id="process-manager-end-cpu-accounting-7de4a0f4c"></a>
#### `xv::process::internal::end_cpu_accounting`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L59)

```doxygen
@fn void xv::process::internal::end_cpu_accounting(Process &process, unsigned long ticks)
@brief 累加本次派发的运行时间，并清除计时起点。
```

<a id="process-manager-create-process-image-247ff370a"></a>
#### `xv::process::internal::create_process_image`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L60)

```doxygen
@fn bool xv::process::internal::create_process_image(Process &process, xv::memory::AddressSpace &image, bool describe)
@brief 通过内存服务为当前线程的陷阱帧和用户信息页建立新地址空间。
```

<a id="process-manager-reset-exec-signals-217bcd6b4"></a>
#### `xv::process::internal::reset_exec_signals`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L61)

```doxygen
@fn void xv::process::internal::reset_exec_signals(Process &process)
@brief 提交新映像时重置信号处置及旧的用户信号帧状态。
```

<a id="process-manager-save-exec-snapshot-e18ebe484"></a>
#### `xv::process::internal::save_exec_snapshot`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L62)

```doxygen
@fn void xv::process::internal::save_exec_snapshot(Process &process, ExecSnapshot &snapshot)
@brief 交换当前任务的 exec 快照。调用者持有任务锁。
```

<a id="process-manager-is-killed-328d5142e"></a>
#### `xv::process::internal::SignalOperations::is_killed`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L67)

```doxygen
@fn bool xv::process::internal::SignalOperations::is_killed(const Process &process)
@brief 在任务锁下检查终止、exec 停止和信号中断。遇到可捕获信号时标记系统调用中断。
```

<a id="process-manager-request-kill-4707470af"></a>
#### `xv::process::internal::SignalOperations::request_kill`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L68)

```doxygen
@fn void xv::process::internal::SignalOperations::request_kill(Process &process)
@brief 在持有任务锁时设置终止标记。
```

<a id="process-manager-termination-status-527578a97"></a>
#### `xv::process::internal::SignalOperations::termination_status`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L69)

```doxygen
@fn int xv::process::internal::SignalOperations::termination_status(const Process &process, int *signal)
@brief 根据整组退出或待处理终止信号得出状态，按需返回信号编号。
```

<a id="process-manager-stop-requested-d72e399f2"></a>
#### `xv::process::internal::SignalOperations::stop_requested`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L70)

```doxygen
@fn bool xv::process::internal::SignalOperations::stop_requested(const Process &process)
@brief 检查是否存在要求停止当前任务的信号。
```

<a id="process-manager-action-9198ae537"></a>
#### `xv::process::internal::SignalOperations::action`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L71)

```doxygen
@fn int xv::process::internal::SignalOperations::action(Process &process, int signal, unsigned long address, unsigned long old, unsigned long restorer)
@brief 读取或修改信号处置。用户地址按调用任务的地址空间解释。
```

<a id="process-manager-mask-090d90c4a"></a>
#### `xv::process::internal::SignalOperations::mask`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L73)

```doxygen
@fn int xv::process::internal::SignalOperations::mask(Process &process, int how, unsigned long address, unsigned long old)
@brief 读取或调整线程的信号屏蔽字。
```

<a id="process-manager-pending-7c4175663"></a>
#### `xv::process::internal::SignalOperations::pending`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L74)

```doxygen
@fn int xv::process::internal::SignalOperations::pending(Process &process, unsigned long address)
@brief 向用户空间复制已屏蔽的待处理信号集合。
```

<a id="process-manager-suspend-011dc3a3c"></a>
#### `xv::process::internal::SignalOperations::suspend`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L75)

```doxygen
@fn int xv::process::internal::SignalOperations::suspend(Process &process, unsigned long address)
@brief 暂时更改屏蔽字并等待可捕获的信号。
```

<a id="process-manager-enter-handler-bf25578da"></a>
#### `xv::process::internal::SignalOperations::enter_handler`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L76)

```doxygen
@fn bool xv::process::internal::SignalOperations::enter_handler(Process &process)
@brief 按待处理信号构造用户信号帧。没有可执行的处理器时正常返回。
```

<a id="process-manager-return-from-handler-24c31250b"></a>
#### `xv::process::internal::SignalOperations::return_from_handler`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L77)

```doxygen
@fn unsigned long xv::process::internal::SignalOperations::return_from_handler(Process &process)
@brief 验证并恢复最近的用户信号帧。无有效帧时返回错误。
```

<a id="process-manager-begin-system-call-36f402660"></a>
#### `xv::process::internal::SignalOperations::begin_system_call`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L78)

```doxygen
@fn void xv::process::internal::SignalOperations::begin_system_call(Process &process)
@brief 清空本次系统调用的信号中断标记。
```

<a id="process-manager-finish-system-call-01d900cb5"></a>
#### `xv::process::internal::SignalOperations::finish_system_call`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L79)

```doxygen
@fn long xv::process::internal::SignalOperations::finish_system_call(Process &process, unsigned flags, unsigned long argument, long result)
@brief 清理文件引用并根据信号状态决定保留结果、返回中断或重启系统调用。
```

<a id="process-manager-address-space-c59390bb7"></a>
#### `xv::process::internal::address_space`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L38)

```doxygen
@fn xv::memory::AddressSpace &xv::process::internal::address_space(const Process &process)
@brief 借用已初始化任务的用户地址空间，用于发送内存服务请求。
```

<a id="process-manager-inherit-credentials-825a068b4"></a>
#### `xv::process::internal::inherit_credentials`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L41)

```doxygen
@fn void xv::process::internal::inherit_credentials(Process &child, const Process &parent)
@brief 复制父任务的凭据快照给新任务。调用者在任务发布前执行。
```

<a id="process-manager-apply-exec-credentials-33ad43e20"></a>
#### `xv::process::internal::apply_exec_credentials`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L42)

```doxygen
@fn void xv::process::internal::apply_exec_credentials(Process &process, unsigned uid, unsigned gid, unsigned mode)
@brief 按已提交执行映像的属主、属组和模式更新有效及保存的身份。
```

<a id="process-manager-set-credential-uid-ca8f7d937"></a>
#### `xv::process::internal::set_credential_uid`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L43)

```doxygen
@fn int xv::process::internal::set_credential_uid(Process &process, unsigned value, bool effective_only)
@brief 按凭据规则设置用户 ID，可只修改有效 UID。
```

<a id="process-manager-set-credential-gid-a9278395e"></a>
#### `xv::process::internal::set_credential_gid`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L44)

```doxygen
@fn int xv::process::internal::set_credential_gid(Process &process, unsigned value, bool effective_only)
@brief 按凭据规则设置组 ID，可只修改有效 GID。
```

<a id="process-manager-set-credential-groups-d1c15251c"></a>
#### `xv::process::internal::set_credential_groups`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L45)

```doxygen
@fn int xv::process::internal::set_credential_groups(Process &process, const unsigned *groups, unsigned count)
@brief 按凭据规则替换附加组列表。
```

<a id="process-manager-set-creation-mask-a97e8733e"></a>
#### `xv::process::internal::set_creation_mask`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L46)

```doxygen
@fn unsigned xv::process::internal::set_creation_mask(Process &process, unsigned mask)
@brief 更新文件创建掩码，返回原掩码。
```

<a id="process-manager-pin-file-1823b581f"></a>
#### `xv::process::internal::pin_file`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L48)

```doxygen
@fn xv::fs::File *xv::process::internal::pin_file(Process &process, int descriptor)
@brief 借用当前系统调用的文件引用。另一个线程关闭 fd 后引用仍然有效。
```

<a id="process-manager-clear-file-pins-101367341"></a>
#### `xv::process::internal::clear_file_pins`

[源码](../../../kernel/services/process/modules/manager/internal/api.cppm#L49)

```doxygen
@fn void xv::process::internal::clear_file_pins(Process &process)
@brief 归还任务在本次操作期间固定的文件引用。
```
