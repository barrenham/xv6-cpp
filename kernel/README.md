# 内核源码导航

从架构模块查找源码。每个功能目录由所属模块的 CMake 构建。C++ 模块名与目录名可以不同。调度器和定时控制分别使用独立的 `xv.scheduler` 和 `xv.timer` 模块。

## 目录与模块边界

- `boundary/` 声明对外请求、事件和 ABI。模块之间通过统一的内核路由发送请求和通知。
- `internal/` 保存私有路由、启动接线和平台适配。单一实现的模块可以直接在边界绑定其接收函数。
- `modules/` 放置子模块和状态所有者。文件描述符由 FS 管理，地址空间由内存服务管理，协议状态由各协议持有。
- 缓冲区和可增长集合采用独立页或分段存储。模块对象保存管理状态与引用，避免把整套记录和报文嵌入单个类型。

`services/` 下的子模块统一从 `modules/<名称>/internal/api.cppm` 向同一服务的其他子模块提供接口。实现文件和私有分区放在所属子模块目录。服务内的 `internal/` 只放 `api.cppm`、`routes.inc` 和 `assembly.cpp`，按需要配置。服务之间通过内核路由通信。

正在使用的文件、网络端点、地址空间和设备通过有类型的引用或句柄传入服务请求。文件系统和地址空间的共享声明位于 `kernel/io/`，服务实现负责对象布局和操作。管道、进程创建、文件打开等操作的失败清理由接收服务或原所有者完成。

## 顶层服务

| 架构模块 | 源码入口 |
|---|---|
| 定时控制 | [定时模块](services/timer/)负责内核节拍和等待时钟。 |
| 进程调度 | [调度器](services/scheduler/)维护调度策略、就绪队列和 CPU 亲和性，使用路由请求[进程模块](services/process/)执行上下文切换。 |
| 进程管理 | [进程管理](services/process/README.md)是生命周期入口。同一目录树还包含线程、信号和进程组。 |
| 沙箱管理 | [沙箱服务](services/sandbox/README.md)维护沙箱、进程归属和用户操作的准入规则。 |
| 字符管理 | [字符模块](services/characters/)分配不可变字符串并管理引用，字符集实现由驱动管理登记。 |
| 内存管理 | [内存服务](services/memory/)管理地址空间、页分配、内核对象和内核栈。共享底层实现位于 [core/memory](core/memory/)。 |
| 文件管理 | [文件系统](services/filesystem/)包含 VFS、打开文件表、块缓存、[内核驻留后端](services/filesystem/modules/resident/)和用户态文件系统协议桥接。[文件系统实现](../user/fs/backends/)由相应适配器接入。 |
| 卷管理 | [卷服务](services/volume/)管理分区、租约和块范围。 |
| 进程间通信 | [IPC](core/ipc/)提供本地端点、共享内存与消息队列。 |
| 网络处理 | [网络服务](services/network/README.md)按对外接口、内部接线和网络子模块组织。 |

## 消息路由

| 架构模块 | 源码入口 |
|---|---|
| 内核路由 | [路径入口](routing/boundary/routes.cppm)汇集各模块声明的内核请求和通知。 |
| 消息契约 | 各模块的 `boundary/` 声明本模块提供的接口、依赖和说明。路由器通过[收集索引](routing/boundary/contracts/)读取这些契约，各模块绑定自己的处理端。 |
| 事件发布和订阅 | [事件主题和历史](routing/modules/events/)保存插件与设备事件。路由器共用的请求和通知实现位于 [routing/internal](routing/internal/)。 |

运行中的内核可用 `routectl list` 检查订阅情况。按接收者查看可用 `routectl list scheduler`、
`routectl list timer` 或 `routectl list io`。构建后的 `kernel_route_boundary` 检查大模块之间的实现导入、内部头文件、必需路由声明和目标文件中的跨域 C/C++ 符号引用。服务实现由路由装配集中导入，订阅者使用各自的边界契约。

`KernelRoutePath` 用 `/` 拼接挂载路径与函数名。例如 `KernelRoutePath{"/storage"} / "acquire"` 标识卷租约请求。挂载路径与提供者分开登记，卷管理的 `/storage/acquire` 和驱动的 `/storage/block_transfer` 共用 `/storage`，各自在所属模块的边界定义。完整路径重复会导致构建失败。

内核使用完整路径选择有类型的工作表项。同步请求在调用者栈上执行，由完整路径对应的接收端直接处理。各模块的 `boundary/requirements.inc` 声明该模块需要的路径，每个公开函数继承其提供者的依赖集合。`boundary/function_requirements.inc` 补充单个函数自己的依赖。`boundary/route_descriptions.inc` 保存中文和英文说明。服务和启动期插件装配结束后，内核校验路径及必要接收方，缺失时打印请求方和完整路径并停止启动。通知主题允许零个订阅者。

`routectl paths /storage` 查看同一挂载路径下各提供者的功能，`routectl show /storage/acquire` 查看单个函数，`routectl deps /storage/transfer` 查看该函数生效的依赖路径。`/kpaths` 是 VFS 挂载的只读路由树。`cat /kpaths/storage/transfer` 显示接收模块、处理端数量和依赖路径。

跨模块请求只传值和句柄。后台任务由所属服务订阅执行路由，进程执行模块只保存工作类型。控制终端引用、栈补页、IPC 对象能力、时钟读取和定时器请求也各有路由。

## 硬件、启动与其他模块

| 职责 | 源码入口 |
|---|---|
| 启动阶段及必需路由验证 | [boot/main.cpp](boot/main.cpp) 发布初始化请求，[路由装配](routing/internal/assembly.cpp) 注册订阅者。 |
| 插件登记、依赖和生命周期 | [plugins](plugins/) |
| 设备树与硬件资源发现 | [设备发现](hardware/) |
| 驱动管理 | [驱动装载和设备绑定](drivers/)。驱动 ELF 的实现在项目根目录的 [drivers](../drivers/)。 |
| 中断管理 | [中断管理](interrupts/)拥有 PLIC、IRQ 线路以及驱动登记凭证，分发时向驱动路由交付事件。 |
| 陷阱入口和系统调用分发 | [陷阱](traps/)和[系统调用](syscalls/)。启动时激活的处理器位于 [syscalls/plugins](syscalls/modules/handlers/)。 |
| 基础设施 | [core](core/)包含架构实现、内存、同步、IPC 和通用支持代码。 |
| 公共 ABI | [io](io/)包含驱动 ABI、插件描述及供用户程序和内核共享的协议头文件。 |

模块路径见 [内核模块与插件路由](../docs/plugin-architecture.md)。历史验收记录和独立 Doxygen 函数目录中的路径对应当时审阅的版本。
