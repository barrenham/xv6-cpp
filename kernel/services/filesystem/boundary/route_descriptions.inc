// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/fs/buffer_append",
  "把一段内核字节追加到分页文件缓冲区。",
  "Append kernel bytes to the paged file buffer.")

XV_ROUTE_DESCRIPTION("/fs/can_reclaim_file_objects",
  "判断当前执行上下文能否安全回收文件对象。",
  "Check whether the current context can safely reclaim file objects.")

XV_ROUTE_DESCRIPTION("/fs/clear_fd_pins",
  "释放当前固定集合持有的所有文件引用。",
  "Release all file references held by the pin set.")

XV_ROUTE_DESCRIPTION("/fs/close_exec_files",
  "关闭标有 FD_CLOEXEC 的描述符。",
  "Close descriptors marked FD_CLOEXEC.")

XV_ROUTE_DESCRIPTION("/fs/close_fd",
  "关闭描述符，可使用代数校验以避免关闭已复用的槽位。",
  "Close a descriptor, optionally checking its generation to avoid closing a reused slot.")

XV_ROUTE_DESCRIPTION("/fs/close_process_files",
  "关闭进程文件上下文里的打开文件。",
  "Close open files in the process file context.")

XV_ROUTE_DESCRIPTION("/fs/create_boot_disk",
  "按启动磁盘索引创建文件系统引导用的磁盘文件对象。",
  "Create a bootstrap disk file object for the specified disk index.")

XV_ROUTE_DESCRIPTION("/fs/create_fd_pins",
  "为短期固定文件引用创建独立的记录集合。",
  "Create a set for temporarily pinning file references.")

XV_ROUTE_DESCRIPTION("/fs/create_fs_resources",
  "创建供文件系统后端查询内核资源的描述端点。",
  "Create the resource-query endpoint used by filesystem backends.")

XV_ROUTE_DESCRIPTION("/fs/create_pipe",
  "创建一个管道并返回成对的读端和写端文件。",
  "Create a pipe and return its paired read and write files.")

XV_ROUTE_DESCRIPTION("/fs/create_process_files",
  "创建进程使用的文件描述符表和工作目录上下文。",
  "Create a process file context with a descriptor table and working directory.")

XV_ROUTE_DESCRIPTION("/fs/create_userfs",
  "创建用户态文件系统服务与内核通信的端点。",
  "Create the endpoint through which a userspace filesystem serves kernel requests.")

XV_ROUTE_DESCRIPTION("/fs/destroy_fd_pins",
  "归还全部固定引用并回收固定记录集合。",
  "Drop all pinned references and destroy the pin set.")

XV_ROUTE_DESCRIPTION("/fs/destroy_process_files",
  "释放文件上下文及其所有描述符和目录引用。",
  "Destroy a file context and release its descriptors and directory reference.")

XV_ROUTE_DESCRIPTION("/fs/duplicate_fd",
  "为同一个打开文件分配另一个描述符。",
  "Allocate another descriptor for the same open file.")

XV_ROUTE_DESCRIPTION("/fs/executable_image",
  "从已打开文件取得可执行映像接口。",
  "Get the executable-image interface for an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_allocate",
  "从打开文件表取得一个尚未绑定后端的文件对象。",
  "Allocate an open-file object before binding its backend.")

XV_ROUTE_DESCRIPTION("/fs/file_bind_endpoint",
  "将打开文件绑定到字符设备端点。",
  "Bind an open file to a character-device endpoint.")

XV_ROUTE_DESCRIPTION("/fs/file_bind_inode",
  "将打开文件绑定到 inode，并配置读写和打开标志。",
  "Bind an open file to an inode with the requested access and open flags.")

XV_ROUTE_DESCRIPTION("/fs/file_bind_ipc_object",
  "将 IPC I/O 对象绑定到打开文件。",
  "Bind an IPC I/O object to an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_bind_network_socket",
  "将网络套接字绑定到打开文件并设置阻塞模式。",
  "Bind a network socket to an open file with its blocking mode.")

XV_ROUTE_DESCRIPTION("/fs/file_exchange_nonblocking",
  "设置打开文件的非阻塞模式并返回原值。",
  "Set an open file's nonblocking mode and return its former value.")

XV_ROUTE_DESCRIPTION("/fs/file_external_references",
  "查询打开文件在消息传递引用之外还有多少引用。",
  "Count an open file's references outside of in-flight messages.")

XV_ROUTE_DESCRIPTION("/fs/file_fcntl",
  "在打开文件对象上执行文件控制命令。",
  "Run a file-control command on the open file.")

XV_ROUTE_DESCRIPTION("/fs/file_getdents64",
  "将打开目录的条目写入 64 位目录记录缓冲区。",
  "Read entries from an open directory into the 64-bit directory record buffer.")

XV_ROUTE_DESCRIPTION("/fs/file_ioctl",
  "将设备控制请求交给打开文件的后端。",
  "Forward a device-control request to the backend of an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_map_file",
  "从打开文件取得指定范围的映射对象及访问权限。",
  "Acquire a file mapping and access permissions for a range of the open file.")

XV_ROUTE_DESCRIPTION("/fs/file_network_socket",
  "取得打开文件绑定的网络套接字接口。",
  "Get the network socket interface bound to an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_nonblocking",
  "读取打开文件当前的非阻塞标志。",
  "Read the current nonblocking flag of an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_object",
  "借用打开文件背后的 I/O 对象。",
  "Borrow the I/O object backing an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_poll",
  "查询打开文件的就绪事件并可登记等待。",
  "Query open-file readiness and optionally register a waiter.")

XV_ROUTE_DESCRIPTION("/fs/file_read",
  "从打开文件向用户缓冲区读取指定字节数。",
  "Read the requested number of bytes from an open file into a user buffer.")

XV_ROUTE_DESCRIPTION("/fs/file_release",
  "归还一个打开文件的引用。",
  "Drop an open-file reference.")

XV_ROUTE_DESCRIPTION("/fs/file_release_message",
  "归还由待接收消息持有的打开文件引用。",
  "Drop an open-file reference held by a queued message.")

XV_ROUTE_DESCRIPTION("/fs/file_resize",
  "请求打开文件的后端改变文件长度。",
  "Request a new file length from the backend of an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_retain",
  "增加打开文件的普通引用。",
  "Acquire an ordinary reference to an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_retain_message",
  "为传递文件描述符的消息保留一个文件引用。",
  "Retain an open file on behalf of a descriptor-passing message.")

XV_ROUTE_DESCRIPTION("/fs/file_seek",
  "按偏移和起点设置打开文件的读写位置。",
  "Seek an open file using an offset and origin.")

XV_ROUTE_DESCRIPTION("/fs/file_stat",
  "把打开文件的状态写入用户缓冲区。",
  "Write the open file's metadata to a user buffer.")

XV_ROUTE_DESCRIPTION("/fs/file_sync",
  "同步打开文件的待写数据。",
  "Synchronize pending writes on an open file.")

XV_ROUTE_DESCRIPTION("/fs/file_write",
  "把用户缓冲区的数据写入打开文件。",
  "Write bytes from a user buffer to an open file.")

XV_ROUTE_DESCRIPTION("/fs/get_fd_flags",
  "读取进程描述符槽位的标志。",
  "Read the flags of a descriptor slot in the process table.")

XV_ROUTE_DESCRIPTION("/fs/inherit_process_files",
  "继承来源进程的描述符和工作目录引用。",
  "Inherit the source process's descriptors and working-directory reference.")

XV_ROUTE_DESCRIPTION("/fs/initialize",
  "初始化 VFS、文件缓存和文件系统后端管理。",
  "Initialize the VFS, file cache, and filesystem backend management.")

XV_ROUTE_DESCRIPTION("/fs/initialize_devices",
  "完成启动期设备登记并封存静态设备表。",
  "Complete boot-time device registration and seal the static device table.")

XV_ROUTE_DESCRIPTION("/fs/inode_attributes",
  "读取 inode 的所有者与权限属性。",
  "Read ownership and permission attributes from an inode.")

XV_ROUTE_DESCRIPTION("/fs/inode_gid",
  "返回 inode 的所属组编号。",
  "Return the inode's group ID.")

XV_ROUTE_DESCRIPTION("/fs/inode_kind",
  "返回 inode 对应的文件类型。",
  "Return the inode's file type.")

XV_ROUTE_DESCRIPTION("/fs/inode_mode",
  "返回 inode 的访问权限模式。",
  "Return the inode's permission mode.")

XV_ROUTE_DESCRIPTION("/fs/inode_read",
  "从指定 inode 和偏移读取数据。",
  "Read bytes from an inode at the supplied offset.")

XV_ROUTE_DESCRIPTION("/fs/inode_read_only",
  "判断 inode 所属文件系统是否只读。",
  "Check whether the inode belongs to a read-only filesystem.")

XV_ROUTE_DESCRIPTION("/fs/inode_same",
  "比较两个 inode 是否标识同一个文件系统节点。",
  "Check whether two inodes identify the same filesystem node.")

XV_ROUTE_DESCRIPTION("/fs/inode_set_attributes",
  "修改 inode 的所有者、组和权限。",
  "Update an inode's owner, group, and permissions.")

XV_ROUTE_DESCRIPTION("/fs/inode_status",
  "查询 inode 的 I/O 元数据。",
  "Query the I/O metadata of an inode.")

XV_ROUTE_DESCRIPTION("/fs/inode_truncate_for_open",
  "为带截断标志的打开操作把 inode 长度清零。",
  "Truncate an inode to zero length for an open request that requests truncation.")

XV_ROUTE_DESCRIPTION("/fs/inode_uid",
  "返回 inode 的所有者用户编号。",
  "Return the inode owner's user ID.")

XV_ROUTE_DESCRIPTION("/fs/inspect_process_files",
  "调用访问器遍历进程的文件描述符记录。",
  "Visit the file descriptor records in a process file context.")

XV_ROUTE_DESCRIPTION("/fs/install_fd",
  "把文件安装到描述符表，可指定最低编号并返回槽位代数。",
  "Install a file in the descriptor table with a minimum slot and optional generation result.")

XV_ROUTE_DESCRIPTION("/fs/last_external_file_ref",
  "通知订阅者某个文件已失去最后一个外部引用。",
  "Notify subscribers when a file loses its final external reference.")

XV_ROUTE_DESCRIPTION("/fs/mapping_backing",
  "获得文件映射对应的内存后备接口。",
  "Get the memory backing interface for a file mapping.")

XV_ROUTE_DESCRIPTION("/fs/mapping_release",
  "归还文件映射对象的引用。",
  "Release a file mapping reference.")

XV_ROUTE_DESCRIPTION("/fs/mount_managed",
  "请求挂载指定类型的文件系统，可提供设备来源和选项。",
  "Request a filesystem mount with a type, optional source and options.")

XV_ROUTE_DESCRIPTION("/fs/mount_userfs",
  "将已建立的用户文件系统端点挂载到指定路径。",
  "Mount an existing userspace filesystem endpoint at a path.")

XV_ROUTE_DESCRIPTION("/fs/pin_fd",
  "按描述符查找文件并把引用加入临时固定集合。",
  "Look up a descriptor and retain its file in the temporary pin set.")

XV_ROUTE_DESCRIPTION("/fs/publish_character",
  "向文件系统登记启动期字符设备及其访问模式。",
  "Register a boot-time character device and its mode with the filesystem.")

XV_ROUTE_DESCRIPTION("/fs/publish_dynamic_character",
  "在运行时向文件系统发布新的字符设备。",
  "Publish a new character device to the running filesystem.")

XV_ROUTE_DESCRIPTION("/fs/reclaim_pages",
  "请求回收可立即回收的文件缓存页。",
  "Reclaim file cache pages that can be reclaimed immediately.")

XV_ROUTE_DESCRIPTION("/fs/reclaim_pages_slow",
  "在允许同步的上下文中尝试撤销和回收文件映射页。",
  "Attempt to revoke and reclaim mapped file pages in a context that allows synchronization.")

XV_ROUTE_DESCRIPTION("/fs/register_userfs",
  "按注册信息建立用户文件系统后端。",
  "Register a userspace filesystem backend from its registration data.")

XV_ROUTE_DESCRIPTION("/fs/retain_fd",
  "根据描述符取得一个调用者持有的文件引用。",
  "Return an owned file reference for a descriptor.")

XV_ROUTE_DESCRIPTION("/fs/retain_working_directory",
  "返回进程当前工作目录的 inode 引用。",
  "Return an owned inode reference to the process's working directory.")

XV_ROUTE_DESCRIPTION("/fs/root_storage_available",
  "发布根文件系统激活所需的根盘插件条件。",
  "Publish the root-storage plugin prerequisite for activating the root filesystem.")

XV_ROUTE_DESCRIPTION("/fs/run_reclaimer",
  "执行文件缓存回收循环。",
  "Run the file cache reclamation loop.")

XV_ROUTE_DESCRIPTION("/fs/set_fd_flags",
  "修改进程描述符槽位的标志。",
  "Update the flags of a descriptor slot in the process table.")

XV_ROUTE_DESCRIPTION("/fs/set_working_directory",
  "把进程的工作目录设为指定 inode。",
  "Set the working directory in a process file context.")

XV_ROUTE_DESCRIPTION("/fs/start_file_reclaimer",
  "启动文件缓存回收任务。",
  "Start the file cache reclamation task.")

XV_ROUTE_DESCRIPTION("/fs/take_fd",
  "移除指定代数的描述符槽位并移交其文件引用。",
  "Detach a descriptor slot with the given generation and transfer its file reference.")

XV_ROUTE_DESCRIPTION("/fs/vfs_allowed",
  "按有效或真实凭据检查 inode 访问权限。",
  "Check inode access using effective or real credentials.")

XV_ROUTE_DESCRIPTION("/fs/vfs_create",
  "在路径处创建指定类型的文件系统节点。",
  "Create a filesystem node of the requested type at a path.")

XV_ROUTE_DESCRIPTION("/fs/vfs_link",
  "为已有节点建立一个硬链接。",
  "Create a hard link to an existing node.")

XV_ROUTE_DESCRIPTION("/fs/vfs_lock",
  "获取 inode 锁以便在访问期间保护其状态。",
  "Lock an inode for protected access to its state.")

XV_ROUTE_DESCRIPTION("/fs/vfs_lookup",
  "查找路径对应的 inode，可选择解析最终符号链接。",
  "Resolve a path to an inode with control over following its final symlink.")

XV_ROUTE_DESCRIPTION("/fs/vfs_lookup_checked",
  "解析路径，同时向调用者返回具体的查找错误。",
  "Resolve a path and return the specific lookup error to the caller.")

XV_ROUTE_DESCRIPTION("/fs/vfs_lookup_parent_checked",
  "查找路径的父目录，并返回末尾名称和错误状态。",
  "Resolve a path's parent and return its final component and error status.")

XV_ROUTE_DESCRIPTION("/fs/vfs_mounts",
  "按序号查询挂载点路径、文件系统类型及只读状态。",
  "Read a mount path, filesystem type and read-only flag by index.")

XV_ROUTE_DESCRIPTION("/fs/vfs_read",
  "在给定偏移读取 VFS 节点，将数据写到指定目的地址。",
  "Read a VFS inode at an offset into the specified destination.")

XV_ROUTE_DESCRIPTION("/fs/vfs_release",
  "归还一个 VFS inode 引用。",
  "Drop a VFS inode reference.")

XV_ROUTE_DESCRIPTION("/fs/vfs_rename",
  "将源路径下的目录项移动或改名。",
  "Move or rename a directory entry from its source path.")

XV_ROUTE_DESCRIPTION("/fs/vfs_symlink",
  "创建保存指定目标路径的符号链接。",
  "Create a symbolic link containing the specified target path.")

XV_ROUTE_DESCRIPTION("/fs/vfs_synchronize_services",
  "请求已挂载的文件系统服务同步待写数据。",
  "Request synchronization of pending writes on mounted filesystem services.")

XV_ROUTE_DESCRIPTION("/fs/vfs_unlink",
  "移除指定路径下的目录项。",
  "Remove the directory entry at the specified path.")

XV_ROUTE_DESCRIPTION("/fs/vfs_unlock",
  "释放已经持有的 inode 锁。",
  "Unlock a previously locked inode.")

XV_ROUTE_DESCRIPTION("/fs/vfs_unlock_release",
  "释放 inode 锁并归还该 inode 引用。",
  "Unlock an inode and drop its reference.")

XV_ROUTE_DESCRIPTION("/fs/vfs_unmount",
  "卸载指定路径上的文件系统。",
  "Unmount the filesystem at the specified path.")
