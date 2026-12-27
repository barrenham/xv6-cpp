// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/drivers/block_capacity",
  "返回整块设备的扇区容量。",
  "Return the capacity of the whole block device in sectors.")

XV_ROUTE_DESCRIPTION("/drivers/boot_drivers",
  "装载启动归档中的设备驱动并绑定匹配的硬件。",
  "Load drivers from the boot archive and bind matching devices.")

XV_ROUTE_DESCRIPTION("/drivers/boot_time_seconds",
  "返回启动时从实时时钟记录的秒数。",
  "Return the real-time clock timestamp recorded at boot, in seconds.")

XV_ROUTE_DESCRIPTION("/drivers/can_power_off",
  "检查平台是否暴露了可用的关机控制寄存器。",
  "Check whether the platform exposes a usable power-off register.")

XV_ROUTE_DESCRIPTION("/drivers/character_close",
  "关闭一个字符设备会话。",
  "Close a character-device session.")

XV_ROUTE_DESCRIPTION("/drivers/character_ioctl",
  "把设备控制命令及缓冲区交给字符设备。",
  "Pass a control command and buffer to a character device.")

XV_ROUTE_DESCRIPTION("/drivers/character_open",
  "打开字符设备会话，可要求非阻塞。",
  "Open a character-device session, optionally in nonblocking mode.")

XV_ROUTE_DESCRIPTION("/drivers/character_poll",
  "查询字符设备的就绪事件，可登记等待。",
  "Query character-device readiness and optionally subscribe for wakeups.")

XV_ROUTE_DESCRIPTION("/drivers/character_read",
  "从字符设备读取数据至调用方缓冲区。",
  "Read from a character device into the caller's buffer.")

XV_ROUTE_DESCRIPTION("/drivers/character_write",
  "把调用方缓冲区的数据写入字符设备。",
  "Write data from the caller's buffer to a character device.")

XV_ROUTE_DESCRIPTION("/drivers/charset_available",
  "检查指定字符集驱动是否已激活。",
  "Check whether the requested charset driver is active.")

XV_ROUTE_DESCRIPTION("/drivers/charset_decode",
  "用指定字符集解码输入开头的一个 Unicode 标量。",
  "Decode one Unicode scalar from the start of the input using the requested charset.")

XV_ROUTE_DESCRIPTION("/drivers/charset_encode",
  "用指定字符集编码一个 Unicode 标量。",
  "Encode one Unicode scalar with the requested charset.")

XV_ROUTE_DESCRIPTION("/drivers/console_device",
  "取得控制台的字符设备接口。",
  "Return the console character-device interface.")

XV_ROUTE_DESCRIPTION("/drivers/console_put_sync",
  "同步输出一个控制台字节，可用于早期启动。",
  "Write one console byte synchronously, including during early boot.")

XV_ROUTE_DESCRIPTION("/drivers/deliver_irq",
  "按绑定凭证把已认领的 IRQ 交给驱动回调。",
  "Deliver a claimed IRQ to its driver callback using the binding cookie.")

XV_ROUTE_DESCRIPTION("/drivers/driver_control",
  "执行驱动模块的管理请求，例如重扫或移除设备。",
  "Run a driver-management operation such as a rescan or removal.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_address",
  "读取网卡的 MAC 地址。",
  "Read an Ethernet device's MAC address.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_carrier",
  "查询网卡是否有物理链路信号。",
  "Check whether an Ethernet device detects carrier.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_count",
  "返回可枚举的以太网设备槽位数。",
  "Return the number of enumerable Ethernet device slots.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_device",
  "按设备槽位取得以太网接口。",
  "Get the Ethernet device interface for a slot.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_online",
  "检查网卡驱动是否处于在线状态。",
  "Check whether the Ethernet device is online.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_promiscuous",
  "设置网卡是否接受非本机目的地址的帧。",
  "Set whether the Ethernet device accepts frames addressed to other hosts.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_receiver",
  "为指定网卡槽位绑定接收端。",
  "Attach a receive endpoint to the specified Ethernet slot.")

XV_ROUTE_DESCRIPTION("/drivers/ethernet_transmit",
  "将一帧以太网数据提交给设备发送。",
  "Submit an Ethernet frame to the device for transmission.")

XV_ROUTE_DESCRIPTION("/drivers/initialize_charsets",
  "登记并激活内置字符集驱动。",
  "Register and activate the built-in charset drivers.")

XV_ROUTE_DESCRIPTION("/drivers/initialize_console",
  "初始化早期控制台串口和终端。",
  "Initialize the early console UART and terminal.")

XV_ROUTE_DESCRIPTION("/drivers/initialize_resources",
  "初始化驱动管理状态并发现板级设备资源。",
  "Initialize driver-management state and discover board device resources.")

XV_ROUTE_DESCRIPTION("/drivers/named_pty_ids",
  "枚举当前已分配的命名 PTY 编号。",
  "Enumerate currently allocated named PTY identifiers.")

XV_ROUTE_DESCRIPTION("/drivers/named_pty_owner",
  "查询命名 PTY 的用户和组。",
  "Query the user and group that own a named PTY.")

XV_ROUTE_DESCRIPTION("/drivers/open_named_pty",
  "按编号打开命名 PTY 的从端设备。",
  "Open the slave side of a named PTY by number.")

XV_ROUTE_DESCRIPTION("/drivers/open_pty",
  "创建一对相连的伪终端主端和从端。",
  "Create a connected pseudoterminal master and slave pair.")

XV_ROUTE_DESCRIPTION("/drivers/pin_terminal",
  "固定一个终端对象的生命周期并返回借用凭证。",
  "Pin a terminal object's lifetime and return its reference.")

XV_ROUTE_DESCRIPTION("/drivers/power_off",
  "通过平台关机接口停止机器。",
  "Power off the machine through the platform interface.")

XV_ROUTE_DESCRIPTION("/drivers/publish_console_devices",
  "将 console、ptmx 和 tty 发布给文件系统。",
  "Publish console, ptmx, and tty to the filesystem.")

XV_ROUTE_DESCRIPTION("/drivers/realtime_nanoseconds",
  "读取实时时钟的纳秒数。",
  "Read the real-time clock in nanoseconds.")

XV_ROUTE_DESCRIPTION("/drivers/realtime_seconds",
  "读取实时时钟的秒数。",
  "Read the real-time clock in seconds.")

XV_ROUTE_DESCRIPTION("/drivers/reboot",
  "通过平台复位接口重启机器。",
  "Reboot the machine through the platform reset interface.")

XV_ROUTE_DESCRIPTION("/drivers/release_named_pty",
  "归还一个命名 PTY 的生命周期引用。",
  "Release a lifetime reference to a named PTY.")

XV_ROUTE_DESCRIPTION("/drivers/resource_irq",
  "按资源索引读取设备的 IRQ 编号。",
  "Query a device's IRQ by resource index.")

XV_ROUTE_DESCRIPTION("/drivers/retain_named_pty",
  "为指定编号的命名 PTY 保留一个引用。",
  "Retain a reference to the named PTY with the given number.")

XV_ROUTE_DESCRIPTION("/drivers/run_hotplug",
  "执行设备热插拔监测和处理循环。",
  "Run the device hotplug monitoring and processing loop.")

XV_ROUTE_DESCRIPTION("/drivers/start_device_monitor",
  "启动驱动设备热插拔监测任务。",
  "Start the driver device hotplug monitor.")

XV_ROUTE_DESCRIPTION("/drivers/synchronize_code",
  "同步指令缓存，使新加载的驱动代码可执行。",
  "Synchronize instruction caches so newly loaded driver code can execute.")

XV_ROUTE_DESCRIPTION("/drivers/terminal_timer",
  "向终端驱动推进一次节拍，以处理定时状态。",
  "Advance terminal driver timing by one tick.")

XV_ROUTE_DESCRIPTION("/storage/block_flush",
  "把块设备尚未持久化的数据刷到设备。",
  "Flush pending block-device writes to the device.")

XV_ROUTE_DESCRIPTION("/storage/block_transfer",
  "从指定扇区起按长度执行块设备读写。",
  "Read or write the requested length on a block device starting at the given sector.")
