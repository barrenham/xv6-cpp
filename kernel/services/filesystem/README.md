# 内核文件系统机制

ext3、xv6、ext4、devfs、proc、ramfs 和 kpaths 作为内核 FS 模块的常驻后端运行。每次挂载拥有独立的后端对象、节点编号和生命周期。`/proc/fsplugins` 用 `PID 0` 表示内核实例。

| 目录 | 当前职责 |
| --- | --- |
| `vfs/` | 通用路径解析、服务根发布、挂载表、卸载与挂载快照 |
| `resident/` | 启动和构造内核后端，提供块存储与系统资源接口 |
| `userfs/` | 统一操作契约、内核实例与用户态端点注册、inode 元数据和服务生命周期 |
| `file/` | File 引用计数、I/O 能力分派、设备注册、启动磁盘及资源能力 |
| `cache/` | 启动/块能力使用的真实块缓存与统计 |
| `buffer/` | 动态页缓冲 |
| `pipe/` | 管道和阻塞/非阻塞等待 |
| `inode/` | 通用 inode 和 FileSystem 能力接口 |
| `platform/` | 复制、凭据、等待、时钟和资源查询 |

每个进程的 fd 表由 descriptors 子模块管理，随使用按需分配槽位。F_DUPFD 可以指定较高的起始编号，中间空段不分配存储。底层 File 对象也按页增长，dup 共享已有对象，open 可以分配新对象。

格式和目录引擎位于 `user/fs/backends/`，由内核常驻后端、兼容用户态服务、镜像工具和原生测试共同使用。VFS 在内核后端上同步执行操作。块后端经内核路由从卷管理取得租约和读写，卸载后归还租约。[卷管理](../volume/README.md)

内置 ext3、xv6 和 ext4 按卷名挂载，例如 `mount -t ext3 -s /dev/vdb1 /mnt`。裸注册名也可用。兼容参数 `0`、`1` 分别指整盘 `vda`、`vdb`。省略来源时，根挂载使用 `vda`，其他挂载使用 `vdb`。

`kernel/io/legacy_dirent.h` 是仍被 read/snapshot 接口使用的目录兼容记录，
`kernel/io/dirent.h` 定义 getdents64；两者均为正在使用的 ABI。

同步由 FS 服务处理：fsync 调用所属后端，sync 同步已挂载服务，块设备同步
刷新实际设备。磁盘格式后端负责日志容量、事务和恢复策略。

`fs_contract` 测试当前块缓存、管道、动态缓冲、File 并发关闭，以及内核
UserFileSystem/VFS 经协议与真实用户态 MemoryBackend 和 wire dispatcher 的
读写、重命名和资源回收。文件系统算法另外由实际用户态后端原生测试、
e2fsprogs 一致性检查及 QEMU 功能回归覆盖。

2026-11-04：44 项相关回归最终全部通过，包含单核/五核设备 ELF 启动、
根服务持久化、真实用户后端桥接、ext3/JBD/xv6/ext4、在线新 FS ELF 加载、
挂载/卸载、权限、快照、设备、GPU 共享映射和网络。日志位于
`build/kernel-cleanup-tests.log` 和 `build/kernel-cleanup-recheck.log`；
后者重跑了补齐设备驱动归档的三个自定义引导用例。结果及二进制 SHA-256
汇总在 `build/kernel-cleanup-acceptance.json`。244 个文件的 clangd 检查通过。

## 路由文件系统

VFS 随默认引导配置把只读的 `kpaths` 后端挂载到 `/kpaths`。后端按路由目录生成文件，读取文件时向路由注册表查询接收模块、已登记处理端和依赖。比如 `/kpaths/storage/acquire` 来自卷管理，`/kpaths/storage/block_transfer` 来自驱动管理。

每个路由文件先显示简体中文说明，再显示英文说明，最后列出路由状态与依赖。启动 xv6 后运行 `cat /kpaths/memory/vm/copy_string` 即可查看。说明按完整路径维护在接口所属模块的 `boundary/route_descriptions.inc`，例如 [内存模块说明](../memory/boundary/route_descriptions.inc)。构建会检查每条路由恰好有一对说明。
