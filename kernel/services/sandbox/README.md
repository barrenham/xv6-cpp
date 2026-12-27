# 沙箱管理

沙箱是独立的上层模块 `xv.sandbox`。[管理器](modules/management/manager.cpp)按 PID 保存进程归属，登记表和规则随实际使用增长。进程模块通过顶层路由发出登记和注销请求，进程记录只提供已有的 PID。所有线程以所属进程的 PID 接受检查。

- 系统启动时建立 `base`，保留系统原有行为。初始用户进程从这里开始，`fork` 继承父进程当前沙箱，`exec` 沿用当前归属。
- 进程可请求合并额外的系统调用拒绝规则。管理器原子地更改整个进程的归属，已有的拒绝规则始终保留。已经由该进程创建的其他进程继续使用各自的规则。最后一个成员归还归属时释放该沙箱。
- [系统调用分发](../../lower/syscalls/boundary/syscall.cpp)通过上下层桥接发送 `sandbox_authorize` 请求。授权发生在查找和调用插件之前，适用于启动插件和运行时扩展。被拒绝的调用直接返回 `-EPERM`。规则变更影响之后接受检查的请求，已经获准的调用可以完成。
- 用户态缺页也检查沙箱归属，后续由内存服务检查映射和访问权限。规则以系统调用号为粒度。已经建立的内存映射由页表和内存服务管理。文件系统、网络和进程 ID 仍使用现有的全局视图。

## 在 xv6 中使用

已有持久根盘时，退出 QEMU 后在宿主机运行 `cmake --build build/dev --target rootfs-update` 安装 `sandboxctl`，然后重启 xv6。

```sh
sandboxctl show
sandboxctl run 20,4096 sandboxctl show
routectl list sandbox
```

第二条命令启动一个受限进程，拒绝 `mkdir` 和扩展调用 `4096`。系统调用号见 [syscall.h](../../lower/syscalls/boundary/syscall.h)，用户接口见 [sandbox.h](../../io/sandbox.h)。`sandboxctl` 通过启动时加载的同名系统调用插件访问沙箱管理器。
