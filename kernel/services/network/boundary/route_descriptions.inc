// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/net/create_socket",
  "创建指定类型和协议的 Internet 套接字。",
  "Create an Internet socket for the requested type and protocol.")

XV_ROUTE_DESCRIPTION("/net/ethernet_receive",
  "将收到的以太网帧交给已绑定的网络接收端。",
  "Deliver a received Ethernet frame to the bound network receiver.")

XV_ROUTE_DESCRIPTION("/net/firewall_control",
  "执行防火墙规则和链的查询或配置命令。",
  "Query or configure firewall rules and chains.")

XV_ROUTE_DESCRIPTION("/net/network_boot",
  "初始化网络协议栈和网络接口。",
  "Initialize the network stack and network interfaces.")

XV_ROUTE_DESCRIPTION("/net/network_control",
  "执行网络管理命令，例如接口、地址或路由配置。",
  "Run network administration commands for interfaces, addresses or routes.")

XV_ROUTE_DESCRIPTION("/net/network_device_changed",
  "通知网络模块某个网卡槽位已插入或移除设备。",
  "Notify networking that a device appeared or disappeared at an Ethernet slot.")

XV_ROUTE_DESCRIPTION("/net/run_timers",
  "执行网络协议定时任务循环。",
  "Run the network protocol timer task loop.")

XV_ROUTE_DESCRIPTION("/net/socket_accept",
  "从 Internet 监听套接字接受一个待处理的连接。",
  "Accept a pending connection from an Internet listener.")

XV_ROUTE_DESCRIPTION("/net/socket_bind",
  "把套接字绑定到指定本地 IP 地址和端口。",
  "Bind a socket to the supplied local IP address and port.")

XV_ROUTE_DESCRIPTION("/net/socket_close",
  "关闭 Internet 套接字并释放其端点资源。",
  "Close an Internet socket and release its endpoint resources.")

XV_ROUTE_DESCRIPTION("/net/socket_connect",
  "把套接字连接到指定远端地址和端口。",
  "Connect a socket to the supplied remote address and port.")

XV_ROUTE_DESCRIPTION("/net/socket_error",
  "查询套接字保存的错误状态。",
  "Read the error state recorded by a socket.")

XV_ROUTE_DESCRIPTION("/net/socket_listen",
  "使面向连接的套接字开始监听并配置排队上限。",
  "Start listening on a connection-oriented socket with the requested backlog.")

XV_ROUTE_DESCRIPTION("/net/socket_name",
  "查询套接字的本地或对端 Internet 地址。",
  "Read the local or peer Internet address of a socket.")

XV_ROUTE_DESCRIPTION("/net/socket_poll",
  "读取网络套接字的就绪事件并可登记等待。",
  "Read network socket readiness and optionally register a waiter.")

XV_ROUTE_DESCRIPTION("/net/socket_read",
  "通过文件 I/O 接口从网络套接字读取数据。",
  "Read socket data through the file I/O interface.")

XV_ROUTE_DESCRIPTION("/net/socket_receive",
  "接收套接字数据，并可返回报文来源地址。",
  "Receive socket data and optionally return its source address.")

XV_ROUTE_DESCRIPTION("/net/socket_receive_timeout",
  "为套接字接收操作配置超时。",
  "Set the receive timeout for a socket.")

XV_ROUTE_DESCRIPTION("/net/socket_send",
  "发送套接字数据，可指定报文目的地址。",
  "Send socket data, optionally supplying the destination address.")

XV_ROUTE_DESCRIPTION("/net/socket_shutdown",
  "按指定方向停止套接字通信。",
  "Shut down the specified direction of socket communication.")

XV_ROUTE_DESCRIPTION("/net/socket_stat",
  "查询网络套接字的文件式元数据。",
  "Read file-style metadata for a network socket.")

XV_ROUTE_DESCRIPTION("/net/socket_write",
  "通过文件 I/O 接口向网络套接字写入数据。",
  "Write socket data through the file I/O interface.")

XV_ROUTE_DESCRIPTION("/net/start_network_timer",
  "启动网络协议的定时服务任务。",
  "Start the network protocol timer service task.")
