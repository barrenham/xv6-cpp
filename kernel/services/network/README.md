# 网络服务

```text
network/
├── boundary/          对外服务、内核路由注册和用户 ABI
├── internal/          网络子模块共用的请求路由接口与协议栈装配
├── modules/           各网络子模块的实现
└── shared/            报文页、地址值类型和网络字节序
```

从 [对外路由绑定](boundary/kernel_routes.cpp) 可以找到 socket 和网络管理请求的入口。用户程序与系统调用共用 [ABI 头文件](boundary/abi/)。以太网接收路由由[网络模块边界](boundary/device_routes.inc)声明，设备操作由[驱动模块边界](../../drivers/boundary/device_routes.inc)声明。

[模块内路由](internal/api.cppm) 定义同步请求的传递方式，[协议栈组装](internal/assembly.cpp) 将请求接到各子模块实例。每个子模块通过自己的 `internal/api.cppm` 提供接口，实现留在该子模块目录。

| 子模块 | 所有的状态或处理职责 |
| --- | --- |
| [socket](modules/socket/) | socket 注册、端口和连接状态 |
| [transport](modules/transport/) | TCP、UDP 报文的编解码与传输算法 |
| [ipv4](modules/ipv4/) · [icmp](modules/icmp/) | IPv4 报文和分片重组、ICMP 应答 |
| [routing](modules/routing/) | 网络路由表、下一跳与源地址选择 |
| [interfaces](modules/interfaces/) | 接口登记、地址配置、回环和隧道 |
| [ethernet](modules/ethernet/) · [arp](modules/arp/) · [bridge](modules/bridge/) | 以太帧分派、邻居解析和二层转发 |
| [dhcp](modules/dhcp/) · [firewall](modules/firewall/) · [management](modules/management/) | 租约、过滤规则和管理命令 |

内核与原生协议栈测试共用 [源码清单](../../../cmake/net-modules.cmake)。
