# xv-labs-cpp-2026

当前版本：`v0.0.4`。

用 C++20 重构的 xv6 RISC-V 教学操作系统。内核按具名模块组织，通过类接口和 RAII 管理设备、内存、文件与进程资源。使用 CMake、Ninja 和 Clang/LLD 构建，在 QEMU 上运行。

这是一个用于个人学习和实验的项目，主要用来理解操作系统原理、练习 C++ 内核设计，并记录实现与验证过程。功能和接口会随学习过程演进。

## 功能

- **图形**：VirtIO-GPU 2D 帧缓冲、VNC 显示、[fbterm 图形终端](docs/fbterm.md)（默认1280×800、自适应字符网格、PTY shell，VNC/串口键盘输入、滚动历史及[异步显示](docs/display-pipeline.md)、[共享显存及GPU滚屏](docs/mapped-gpu.md)）。
- **内存**：设备树 RAM 发现、伙伴/链表页分配器、可选空闲链表/位图 slab、Sv39 页表与大页映射、虚拟区域登记、按需内核栈及应急补页、写时复制 fork、[匿名/文件 mmap、mprotect 与同步写回](docs/memory-mapping.md)。
- **进程**：多核调度、动态进程登记、信号处理、进程组、shell 作业控制、历史编辑/补全、脚本与环境变量。
- **文件与终端**：日志文件系统、VFS、devfs/ramfs、动态 RAM/磁盘挂载、持久 rootfs、符号链接、pwd/cp/mv、随机文件 I/O、统一 I/O 后端、[用户态 FS 并发通道与元数据缓存](docs/fs-concurrency.md)、管道、TTY/命名 PTY、procfs、ps/free、poll 与非阻塞 I/O。
- **进程通信**：本地 socketpair、[具名 Unix socket](docs/posix-ipc.md)、描述符传递、POSIX 共享内存与[具名消息队列](docs/posix-message-queues.md)（优先级、阻塞/非阻塞、绝对超时）。
- **用户与权限**：UID/GID、附加组、文件权限、umask、登录与密码、用户/组管理、普通用户改密、chmod/chown。
- **网络**：E1000、IPv4、ARP、ICMP、TCP/UDP、socket、多网卡、网桥、IP-in-IP 隧道与 IPv4 报文过滤。
- **网络应用**：DHCP 自动取址、DNS 解析、netctl、nslookup、iptables、HTTP curl、ping 和 clear。

## 构建与运行

首次使用时安装 Conda 和 `qemu-system-riscv64`，在项目根目录执行：

```sh
conda env create -f environment.yml
conda activate OS-LAB
cmake --preset dev
cmake --build build/dev --target rootfs-create
cmake --build build/dev --target qemu
```

已有自己的根盘时无需再次运行 `rootfs-create`，直接使用 `qemu` 目标启动。

QEMU 通过 `-kernel kernel.elf` 进入内核，并用 `-initrd` 预加载用户态 `fsboot`。
默认目标会自动提供该引导数据；根文件系统（ext3 或 xv6）、devfs、procfs 和 ramfs 均由独立用户进程服务，内核保留 VFS、IPC 和设备机制。
手工启动时也需要 `-initrd build/dev/user/image/_fsboot`，缺少它不会回退到内核 FS。
五种后端各自是独立 ELF 和 C++ 模块。新后端可按 `/etc/fsplugins/*.conf` 清单发现并加载，无需重新链接内核或 fsboot。
驱动可通过通用 Control 通道提供原生功能，见 [FS 驱动契约](docs/fs-driver-contract.md)。
独立构建、安装及根插件扩展见 [FS 插件开发规范](docs/fs-plugin-authoring.md)，示例位于 `examples/fs-plugin/`。
运行中的系统可以实时安装并挂载新 ELF；独立编译与传入步骤见 [热加载文件系统](docs/fs-hot-loading.md)。
可选的真实 [ext4 驱动](docs/ext4.md) 用于验证这一流程，目前只读，默认不预装。

常用设备由七个独立内核态 ELF 提供：VirtIO 块设备、UART、熵源、内存伪设备、
GPU、键鼠和 e1000。默认引导归档携带模块与 `drivers/boot.list`，根盘访问前
自动加载、匹配并绑定；有第二块磁盘时自动发布 vdb。用户态也可在运行中
加载和绑定新 ELF，见 [运行时内核驱动模块](docs/kernel-driver-modules.md)。
迁移验证与当前限制见 [FS 服务迁移](docs/fs-service-migration.md)。

串口终端中的 `Ctrl-C` 由 xv6 处理。前台命令通常会收到 `SIGINT`。
要退出 QEMU，先按 `Ctrl-a`，再按 `x`。运行测试：

```sh
ctest --preset dev
```

Fork 性能门禁（单核/五核各 3 轮，1000 子进程，5 秒上限）：

```sh
cmake --build build/dev --target fork-performance
```

计量范围和结果位置见 [fork 性能测试](docs/fork-performance.md)。

默认启动 5 核，使用 `data/rootfs.img` 作为挂载到 `/` 的持久根文件系统。首次创建以干净的构建镜像为种子，不默认导入旧账户；使用者在首次启动时设置自己的 root 密码，没有默认密码。登录进入 `/root`，账户位于 `/etc`，普通用户主目录位于 `/home`。后续构建不会覆盖 rootfs；内核更新直接生效，更新已安装的用户程序时，退出 QEMU 后运行 `cmake --build build/dev --target rootfs-update`，会先备份并保留账户和用户目录。系统通过 DHCP 获取地址，客体 shell 中可以运行：

```sh
netctl dhcp wait eth0
nslookup example.com
curl http://example.com/
```

要生成另一份独立 rootfs，可配置 `-DXV_ROOTFS_IMAGE="$PWD/data/my-rootfs.img"` 后再次运行 `rootfs-create`。该目标要求输出尚不存在，不会覆盖已有磁盘。

## 将 user 程序安装到已有系统

修改 `user/` 下的程序后，先在客体执行 `sync`，再退出使用该根盘的 QEMU。在项目根目录运行：

```sh
conda activate OS-LAB
cmake --preset dev
cmake --build build/dev --target rootfs-update
cmake --build build/dev --target qemu
```

`rootfs-update` 会先编译用户程序并生成安装种子，再将清单内的程序安装到已有的 `data/rootfs.img`（或配置的 `XV_ROOTFS_IMAGE`）。例如本次的 `curl`、`ping` 和 `clear` 安装到 `/bin`。更新前会备份根盘，原有账户、密码和用户文件保留。

新增应用放入 `user/apps/<分类>/<应用>/`，在应用的 `sources.cmake` 中登记源文件，再加入 `user/apps/programs.cmake` 的应用清单，再执行上述命令。普通应用安装到 `/bin`，指定的管理命令安装到 `/sbin`，测试程序安装到 `/usr/tests`。仅重新编译不会更新已有根盘；已有系统使用 `rootfs-update`，无需再次创建根盘。完整步骤、自定义根盘和预览方式见 [rootfs 工具说明](docs/rootfs-tools.md)。

## 文档

- [v0.0.4 版本说明](docs/releases/v0.0.4.md)：运行时调度切换、线程、设备热插拔、关机重启和终端工具。
- [v0.0.3 版本说明](docs/releases/v0.0.3.md)：图形终端、共享显存、GPU 视口滚屏及系统基础设施更新。
- [v0.0.2 版本说明](docs/releases/v0.0.2.md)：rootfs 工具、防火墙与网络层重构。

- [rootfs 创建与程序更新](docs/rootfs-tools.md)：新使用者设置自己的密码，离线更新现有系统程序。
- [内核源码导航](kernel/README.md)
- [内核模块与插件路由](docs/plugin-architecture.md)
- [开发指南](docs/development.md)：构建选项、调试和 clangd 配置。
- [系统开发文档](docs/README.md)：模块设计、网络协议与用户态接口。
- [通用 FS 桥接插件与动态注册](docs/user-filesystems.md)：具名注册、统一挂载、SDK 与独立归档后端。
- [文件按需分页、统一页缓存、FS 并行与服务管理](docs/four-extensions.md)。
- [用户应用分类与源文件组织](user/apps/README.md)。
- [六项系统扩展与验证](docs/extension-goal.md)：设备发现、自动绑定、IPC、FS 并发缓存和内存映射。
- [块缓存哈希索引、锁拆分与前后对照](docs/block-cache.md)。
- [ps/free 列宽与真实 Tab 验证](docs/terminal-columns.md)。
- [截止时间队列与网络超时任务](docs/deadline-timers.md)：一次性唤醒、协议超时后台处理及延迟/CPU 实测。
- [内核函数导航](docs/functions/kernel/README.md)：独立 Doxygen 函数说明。

## 来源与许可

基于 xv6-labs-2026，采用 [MIT 许可](LICENSE)。上游说明见 [README.xv6](README.xv6)。

IPv4 报文过滤与 `iptables` 命令的分层设计、用法及支持范围见 [防火墙说明](docs/network-firewall.md)。

Slab 的接口、实现选择与性能门禁见 [slab 对象分配](docs/slab.md)。

fbterm的XV Mono灰度字形派生自DejaVu Sans Mono，字体采用其[原字体授权](user/apps/terminal/fbterm/FONT-LICENSE.txt)。
