# 系统调用插件

启动 hart 初始化统一插件管理器后，从内核 ELF 的插件段读取内置系统调用描述符。每个调用以编号为键登记并激活。调用时，陷阱通过 `/syscall/system_call` 发布请求，系统调用分发器从 a7 读取编号、查询已激活的处理器，并将结果写回 a0。

| 源码 | 职责 |
| --- | --- |
| `syscall.cppm` / `syscall.cpp` | 启动入口、陷阱分发、结果和停止信号重试 |
| `registry.cppm` / `registry.cpp` | 启动插件登记和运行时编号注册表 |
| `boot_plugin.h` | 内置插件描述符与声明宏 |
| `arguments.cppm` / `arguments.cpp` | 共享参数读取模块，用户地址通过内存服务访问 |
| `plugins/` | 独立 C++ 模块，包含文件、进程、虚拟内存、IPC、网络和诊断处理器 |
| `syscall.h` | 内核与用户程序共享的调用编号 |

每个内置处理器在所属模块使用 `XV_BOOT_SYSCALL` 声明。描述符可携带启动初始化回调和停止信号重试标志 `RestartOnStop`。启动发现无效描述符、重复编号或激活失败时终止启动。用户态继续使用原来的 ecall、寄存器和编号约定。

`pluginctl list` 可查询加载结果，内置系统调用显示为 `syscall:<名称> ... builtin active`。用户定义的 4096–4111 号服务使用同一个分发注册表。运行时解绑及服务失败会撤销对应项。[系统调用扩展](../../../docs/plugin-architecture.md#系统调用插件)

页表处理函数通过 `xv.memory` 调用页表服务，填充与数组长度通过
`xv.runtime` 访问，寄存器和 TLB 操作导入 `xv.arch`，诊断导入 `xv.print`。
陷阱入口推进用户 PC、检查 killed、开中断等职责仍由 `xv.trap` 管理。

`SYS_ioctl=40` 通过 `plugins/sysfile.cpp` 解析描述符、请求号和机器字宽参数，调用
`OpenFileTable::ioctl()`。只向字符设备转发，由设备验证请求和用户缓冲；
普通文件、管道、无效描述符及不支持的请求返回 -1。TTY 请求和结构布局见
`kernel/io/termios.h`，用户态封装位于 `user/runtime/termios.cpp`。

进程身份系统调用编号为 getpgrp=41、setpgid=42、getsid=43、setsid=44。
`plugins/sysproc.cpp` 只读取参数并转发给 `xv.process`；组/会话查找、权限和资源回收
由 `ProcessGroups` 管理。用户声明与汇编入口分别位于 user.h 和 usys.S。

`sigsend=45` 显式指定目标与信号，支持 SIGINT、SIGKILL、SIGTERM，以及信号 0
探测；旧 kill(pid) 保持 ABI 和退出状态。错误返回 -1，具体选择和状态约定见
[信号说明](../../services/process/modules/signals/README.md)。

`sigdisposition=46` 设置可捕获信号的默认或忽略动作，返回旧的默认/忽略分类。
TIOCSCTTY/TIOCGPGRP/TIOCSPGRP 通过原 ioctl 接口实现；用户态增加
`tcgetpgrp/tcsetpgrp`。更改和查询前台组受控制终端与会话关系约束。

`waitpid=47` 按 PID/进程组选择自己的子进程，支持 WNOHANG/WUNTRACED/WCONTINUED，
使用 wait.h 的状态编码。旧 wait 仍返回普通退出值。停止信号导致可重试 syscall
无传输返回 -1 时，分发器保留参数并回退 ecall，继续后重新执行，部分传输不重放。

`openpty=48` 接收可写的 int[2] 用户地址，原子安装匿名 master/slave 两个
描述符；分配、描述符不足或复制失败会撤销安装并释放资源。端点是动态字符
设备，不经过 inode/主设备号查找。接口及关闭语义见 [PTY 说明](../drivers/tty/docs/pty.md)。

`poll=49` 接收 pollfd 数组、元素数量和毫秒超时，查询并等待文件描述符就绪，
支持 IN/OUT/ERR/HUP/NVAL。每次调用向对象登记等待项，triggered 与进程锁关闭查询到睡眠的竞态窗口；接口、
信号和精度约定见 [poll 说明](../../services/filesystem/poll.md)。

`fcntl=50` 实现 F_GETFL/F_SETFL，状态属于 File 并由 dup/fork 共享。open 支持
O_NONBLOCK，流设备读写无进展返回 -EAGAIN，保留原有错误 -1 和 EOF 0；不引入
libc errno。接口与短写约定见 [非阻塞 I/O](../../services/filesystem/nonblocking.md)。

`sigaction=51`、`sigprocmask=52`、`sigpending=53`、`sigsuspend=54` 提供用户信号接口，
`sigreturn=26` 启用原先预留的编号。sigaction 汇编入口自动传入用户 restorer 地址；
信号帧只含用户上下文。分发器保留 sigreturn 恢复的 a0，可捕获信号中断无进展操作
时返回 -EINTR；SA_RESTART 按接口规则重新执行。详见 [信号机制](../../services/process/modules/signals/README.md)。
