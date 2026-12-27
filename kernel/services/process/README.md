# 进程服务

```text
process/
├── boundary/          xv.process 主接口和外部路由
└── modules/
    ├── address_space/internal/api.cppm   地址空间同步
    ├── arch/internal/api.cppm            CPU、寄存器和执行
    ├── credentials/internal/api.cppm     进程凭据
    ├── exec/internal/api.cppm            ELF 装载
    ├── lifecycle/internal/api.cppm       进程描述符与生命周期
    ├── signals/internal/api.cppm         信号状态与用户处理
    └── manager/
        ├── internal/
        │   ├── api.cppm                 请求与任务凭证入口
        │   ├── routes.inc               请求签名清单
        │   └── assembly.cpp             启动时绑定请求
        ├── process_manager.cppm         管理协调器声明
        ├── process_manager.cpp          管理协调器实现
        ├── records/                     执行、信号、exec 记录和凭证绑定
        ├── files/                       文件引用
        ├── families/                    亲子关系与子进程事件
        ├── groups/                      进程组、会话和终端控制
        ├── signals/                     投递和唤醒协调
        ├── storage/                     描述符的分配、索引与回收
        ├── threads/                     线程创建、加入和退出
        └── wait/                        睡眠、唤醒和 poll 等待
```

[对外接口](boundary/process.cppm) 对接内核服务路由。[服务入口](boundary/service.cpp) 将创建、退出、等待、信号和进程组等请求转给 [内部路由](modules/manager/internal/api.cppm)。[启动接线](modules/manager/internal/assembly.cpp) 创建内部服务对象并注册处理者。调度器通过任务句柄关联进程。就绪、挂起和上下文切换经内核路由交换，下层调用经上下层桥接进入进程服务。

全部子模块沿用 `manager/` 的结构。`internal/api.cppm` 是兄弟模块的唯一入口。有独立路由时，`internal/` 还可放 `routes.inc` 和 `assembly.cpp`。功能实现放在子模块根目录或其功能子目录。

`boundary/process.cppm` 是唯一的公开模块接口，导出启动装配使用的 `wire_service_routes()`。其他内核服务通过系统路由调用进程服务。私有的 `boundary/api.cppm` 声明路由接线使用的服务函数。

`manager/internal/api.cppm` 提供内部路由和任务操作。启动装配把请求绑定到私有的 `ProcessManager`。记录管理器和线程组资源布局归 `manager/` 所有，`Process`、架构和装载子模块调用操作接口。

## 状态归属

进程描述符保存进程锁、生命周期状态、执行 ID、名称和代际序号。记录绑定存放在由 `manager` 拥有的存储节点里。调用者通过管理 API 借用地址空间和 FS 上下文，凭据修改通过具体操作执行。

| 每任务记录 | manager 内部所有者 |
| --- | --- |
| 调度任务引用、内核栈、陷阱帧和执行上下文 | `ExecutionStateManager` |
| 待处理信号、信号帧和系统调用中断状态 | `SignalStateManager` |
| 线程组引用、join 和退出结果 | `ThreadStateManager` |
| 文件引用凭证和 FS 工作线程标记 | `TaskFilesManager` |
| exec 快照 | `ExecStateManager` |
| 通道、用户字等待和预留 poll 存储 | `WaitStateManager` |
| 进程组成员身份 | `MembershipManager` |
| 亲子关系和子事件 | `ProcessFamiliesManager` |

跨子模块保留 `ProcessToken`。类型化记录凭证由管理器内部使用。进程存储为每次分配签发全局唯一的 64 位序号。序号达到上限时分配失败，旧值永远不会重新签发。调用 `find_token()` 可检验凭证并取得持有进程锁的描述符。旧凭证即使遇到同一 PID 或同一 slab 地址复用也会失败。

管理器可以从已由调度器、进程锁或所属队列保护生命周期的描述符定位其存储节点，再按固定槽位访问记录。这条路径是 O(1)。存储将各管理器的记录和描述符放入同一次 slab 分配，释放前完成等候摘链、组成员撤销和调度任务退役。类型化凭证本身不延长任务生命周期。

| 状态 | 所有者 |
| --- | --- |
| PID、TID、线程组、亲子关系和退出状态 | 进程服务 |
| 寄存器、内核栈、执行上下文和切换协议 | [进程执行模块](modules/arch/execution.cpp) |
| 就绪队列、策略记账和 CPU 亲和性 | [调度模块](../scheduler/) |
| 每核中断嵌套和恢复状态 | [同步基础设施](../../core/sync/platform/kernel_platform.cpp) |
| FD 表、工作目录、系统调用期间的文件引用 | [FS 描述符服务](../filesystem/modules/descriptors/process_files.cpp) |
| 地址空间对象、页表和映射 | [内存服务](../memory/boundary/service.cpp) |
| 进程组、会话、信号和等待协议 | [内部子模块](modules/) |
| 亲子关系、子进程事件队列和 waitpid 领取 | [ProcessFamiliesManager](modules/manager/families/process_families_manager.cppm) |

`ProcessManager` 协调生命周期请求。它通过 `ProcessFamiliesManager` 管理亲子关系，通过 `ProcessGroups` 管理进程组和会话，通过 `WaitChannels` 管理睡眠和唤醒，并由 `ProcessStore` 分配与回收描述符。亲子关系记录在存储节点中独立于 `Process`，由线程组首领使用。家庭锁保护关系及事件队列，进程锁保护生成事件所需的运行状态。回收前先摘除关系和通知队列节点。

线程组共享凭据，以及 FS 上下文和内存地址空间的引用。创建线程时直接复用所在进程的两个上下文，每个线程独立保存自己的文件引用记录句柄。描述符从表中取出时由 FS 保持引用，因此并发 close 或重用 FD 不影响已经开始的系统调用。

- fork 在发布子任务前，经 FS 请求继承描述符和工作目录，经内存请求复制地址空间。
- exec 通过 FS 请求关闭 CLOEXEC 描述符，地址空间的替换由内存服务执行。
- 退出时先在可睡眠路径释放文件引用、映射和目录。回收任务时再归还已清理的上下文和状态记录。

进程锁保护信号帧、等待状态和上下文交接。调度队列使用自己的锁，领取任务时先释放队列锁，再请求进程模块取得进程锁。等待记录由进程模块持有。每个任务预留一份记录，嵌套等待按需取得存储。调用方拿到等待句柄后可通过路由登记通道、设置截止时间、等待和释放。陷阱与系统调用使用值消息读取参数、更新程序计数器及写回返回值。

网络定时、IPC 回收、文件缓存回收和设备热插拔通过内核调度任务运行。内核任务使用独立的内部标识、内核栈和等待记录，绕过用户进程注册与地址空间、文件表、沙箱登记。因此 `/proc` 的 PID 目录、`ps` 和进程创建计数面向用户进程。
