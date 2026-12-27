// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/ipc/close_endpoint",
  "关闭一个 IPC I/O 端点。",
  "Close an IPC I/O endpoint.")

XV_ROUTE_DESCRIPTION("/ipc/collect_deferred_socket_cycles",
  "执行已经延迟排队的套接字循环引用回收。",
  "Collect socket reference cycles whose reclamation was deferred.")

XV_ROUTE_DESCRIPTION("/ipc/collect_socket_cycles",
  "查找并回收因文件描述符传递形成的套接字引用环。",
  "Find and collect socket reference cycles caused by descriptor passing.")

XV_ROUTE_DESCRIPTION("/ipc/local_accept",
  "取出本地监听套接字的一个待处理连接。",
  "Accept a pending connection from a local listener.")

XV_ROUTE_DESCRIPTION("/ipc/local_address",
  "查询本地套接字自身或对端的地址。",
  "Read the local or peer address of a local socket.")

XV_ROUTE_DESCRIPTION("/ipc/local_attach_file",
  "把本地套接字与所属打开文件关联。",
  "Associate a local socket with the open file that owns it.")

XV_ROUTE_DESCRIPTION("/ipc/local_bind_path",
  "把本地套接字绑定到文件系统中的路径。",
  "Bind a local socket to a filesystem path.")

XV_ROUTE_DESCRIPTION("/ipc/local_cancel",
  "取消本地套接字传输端的待处理操作。",
  "Cancel pending operations on the local socket transport.")

XV_ROUTE_DESCRIPTION("/ipc/local_connect_path",
  "连接到位于指定路径的本地套接字。",
  "Connect to a local socket at the supplied path.")

XV_ROUTE_DESCRIPTION("/ipc/local_connected",
  "检查本地套接字是否已经建立连接。",
  "Check whether a local socket is connected.")

XV_ROUTE_DESCRIPTION("/ipc/local_listen",
  "把本地套接字设为监听状态并设置待连接队列上限。",
  "Start listening on a local socket with the specified backlog.")

XV_ROUTE_DESCRIPTION("/ipc/local_receive",
  "从本地套接字接收向量数据及附带的文件权利。",
  "Receive vectored data and attached descriptor rights from a local socket.")

XV_ROUTE_DESCRIPTION("/ipc/local_send",
  "向本地套接字发送向量数据，可附带文件权利。",
  "Send vectored data and optional descriptor rights on a local socket.")

XV_ROUTE_DESCRIPTION("/ipc/local_shutdown",
  "按指定方向关闭本地套接字通信。",
  "Shut down the requested direction of a local socket connection.")

XV_ROUTE_DESCRIPTION("/ipc/local_socket",
  "创建指定类型的本地套接字端点。",
  "Create a local socket endpoint of the requested type.")

XV_ROUTE_DESCRIPTION("/ipc/local_type",
  "查询本地套接字的类型。",
  "Return the type of a local socket.")

XV_ROUTE_DESCRIPTION("/ipc/query_local_socket",
  "从通用 I/O 对象查询本地套接字能力。",
  "Query a generic I/O object for its local socket capability.")

XV_ROUTE_DESCRIPTION("/ipc/query_message_queue",
  "从通用 I/O 对象查询 POSIX 消息队列能力。",
  "Query a generic I/O object for its POSIX message queue capability.")

XV_ROUTE_DESCRIPTION("/ipc/query_shared_memory",
  "从通用 I/O 对象查询 POSIX 共享内存能力。",
  "Query a generic I/O object for its POSIX shared-memory capability.")

XV_ROUTE_DESCRIPTION("/ipc/queue_attributes",
  "读取 POSIX 消息队列的容量、消息大小和当前消息数。",
  "Read the POSIX queue's capacity, message size limit, and current message count.")

XV_ROUTE_DESCRIPTION("/ipc/queue_open",
  "按名称打开或创建 POSIX 消息队列。",
  "Open or create a named POSIX message queue.")

XV_ROUTE_DESCRIPTION("/ipc/queue_receive",
  "从 POSIX 消息队列接收一条消息，可指定非阻塞或截止时间。",
  "Receive a POSIX queue message with optional nonblocking mode or a deadline.")

XV_ROUTE_DESCRIPTION("/ipc/queue_send",
  "以指定优先级向 POSIX 消息队列发送一条消息。",
  "Send a message to a POSIX queue at the specified priority.")

XV_ROUTE_DESCRIPTION("/ipc/queue_unlink",
  "从 POSIX 命名空间删除消息队列名称。",
  "Remove a message queue name from the POSIX namespace.")

XV_ROUTE_DESCRIPTION("/ipc/reclaim_named_sockets",
  "回收已经脱离命名空间且可安全释放的套接字。",
  "Reclaim retired named sockets whose resources can now be released safely.")

XV_ROUTE_DESCRIPTION("/ipc/release_rights",
  "归还 IPC 消息中持有的文件描述符引用。",
  "Release descriptor references held by an IPC message.")

XV_ROUTE_DESCRIPTION("/ipc/request_socket_reclamation",
  "安排后续执行套接字回收工作。",
  "Schedule deferred socket reclamation.")

XV_ROUTE_DESCRIPTION("/ipc/run_collector",
  "执行 IPC 套接字垃圾回收循环。",
  "Run the IPC socket collection loop.")

XV_ROUTE_DESCRIPTION("/ipc/shared_copy",
  "在共享内存对象的指定偏移与调用方缓冲区之间复制数据。",
  "Copy data between a shared-memory range and the caller's buffer.")

XV_ROUTE_DESCRIPTION("/ipc/shared_length",
  "读取共享内存对象的当前长度。",
  "Read the current length of a shared-memory object.")

XV_ROUTE_DESCRIPTION("/ipc/shared_mapping",
  "从给定偏移创建共享内存映射的后备对象。",
  "Create mapping backing for a shared-memory object at the supplied offset.")

XV_ROUTE_DESCRIPTION("/ipc/shared_open",
  "按名称打开或创建 POSIX 共享内存对象。",
  "Open or create a named POSIX shared-memory object.")

XV_ROUTE_DESCRIPTION("/ipc/shared_unlink",
  "移除 POSIX 共享内存对象的名称，现有引用继续有效。",
  "Remove a POSIX shared-memory name while existing references remain valid.")

XV_ROUTE_DESCRIPTION("/ipc/shared_writable",
  "检查当前共享内存打开视图是否允许写入。",
  "Check whether the current shared-memory view permits writes.")

XV_ROUTE_DESCRIPTION("/ipc/socket_pair",
  "创建一对已相连的本地套接字端点。",
  "Create a connected pair of local socket endpoints.")

XV_ROUTE_DESCRIPTION("/ipc/start_socket_collector",
  "启动本地套接字引用和资源的回收任务。",
  "Start the reclamation task for local socket references and resources.")
