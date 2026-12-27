// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/memory/activate_kernel",
  "为当前 hart 启用内核页表。",
  "Activate the kernel page table on the current hart.")

XV_ROUTE_DESCRIPTION("/memory/allocate_module",
  "分配用于映射可加载内核模块的虚拟内存区间。",
  "Allocate a virtual memory range for a loadable kernel module.")

XV_ROUTE_DESCRIPTION("/memory/allocate_object",
  "分配满足字节数与对齐要求的内核小对象存储。",
  "Allocate storage for a small kernel object of the requested size and alignment.")

XV_ROUTE_DESCRIPTION("/memory/allocate_page",
  "按页阶申请物理页块。",
  "Allocate a physical page block of the requested order.")

XV_ROUTE_DESCRIPTION("/memory/allocate_process_object",
  "从进程描述符专用对象池申请存储。",
  "Allocate storage from the process descriptor object pool.")

XV_ROUTE_DESCRIPTION("/memory/allocate_stack",
  "为内核栈保留内核虚拟地址区间并建立初始映射。",
  "Reserve a kernel stack virtual range and establish its initial mappings.")

XV_ROUTE_DESCRIPTION("/memory/backing/blocking_load",
  "判断映射后备的页加载是否可能阻塞。",
  "Check whether loading a page from this mapping backing can block.")

XV_ROUTE_DESCRIPTION("/memory/backing/demand_paged",
  "判断后备对象是否按需调入页。",
  "Check whether the mapping backing loads pages on demand.")

XV_ROUTE_DESCRIPTION("/memory/backing/enable_write",
  "请求后备对象允许可写映射。",
  "Ask the mapping backing to permit a writable mapping.")

XV_ROUTE_DESCRIPTION("/memory/backing/length",
  "查询映射后备对象的逻辑字节长度。",
  "Read the logical byte length of the mapping backing.")

XV_ROUTE_DESCRIPTION("/memory/backing/load_page",
  "从映射后备调入指定页，并返回加载状态。",
  "Load a page from the mapping backing and report the load status.")

XV_ROUTE_DESCRIPTION("/memory/backing/loads_pinned",
  "查询后备加载返回的页是否已固定。",
  "Determine whether pages returned by the backing loader are pinned.")

XV_ROUTE_DESCRIPTION("/memory/backing/page",
  "查询映射后备当前提供的指定页。",
  "Get the requested page currently supplied by the mapping backing.")

XV_ROUTE_DESCRIPTION("/memory/backing/page_available",
  "检查指定页当前是否可从映射后备取得。",
  "Check whether the requested page is currently available from the backing.")

XV_ROUTE_DESCRIPTION("/memory/backing/release",
  "归还一个映射后备引用。",
  "Release a mapping backing reference.")

XV_ROUTE_DESCRIPTION("/memory/backing/retain",
  "取得一个映射后备的共享引用。",
  "Acquire another reference to a mapping backing.")

XV_ROUTE_DESCRIPTION("/memory/backing/synchronize",
  "请求映射后备同步指定页范围。",
  "Request synchronization of a page range on the mapping backing.")

XV_ROUTE_DESCRIPTION("/memory/boot_image",
  "查询启动加载器提供的内存引导映像。",
  "Query the in-memory boot image supplied by the bootloader.")

XV_ROUTE_DESCRIPTION("/memory/create_address_space",
  "创建一个受内存模块管理的地址空间对象。",
  "Create an address-space object managed by the memory service.")

XV_ROUTE_DESCRIPTION("/memory/destroy_address_space",
  "销毁地址空间并释放它所拥有的映射资源。",
  "Destroy an address space and release its mapping resources.")

XV_ROUTE_DESCRIPTION("/memory/discard_module",
  "释放指定基址的内核模块虚拟内存区间。",
  "Release the kernel module memory range at the supplied base.")

XV_ROUTE_DESCRIPTION("/memory/enable_file_reclaim",
  "接通内存分配器的文件页回收请求。",
  "Connect the allocator's file page reclamation requests.")

XV_ROUTE_DESCRIPTION("/memory/executable_address",
  "检查某个内核虚拟地址的映射是否可执行。",
  "Check whether the kernel virtual address is mapped as executable.")

XV_ROUTE_DESCRIPTION("/memory/free_object",
  "把小对象存储归还其分配器，并报告是否成功。",
  "Return small-object storage to its allocator and report success.")

XV_ROUTE_DESCRIPTION("/memory/free_page",
  "把物理页块以原来的页阶归还分配器。",
  "Return a physical page block to the allocator with its original order.")

XV_ROUTE_DESCRIPTION("/memory/free_pages",
  "返回当前可分配的物理页面数量。",
  "Return the current number of available physical pages.")

XV_ROUTE_DESCRIPTION("/memory/free_process_object",
  "把进程描述符存储归还专用对象池。",
  "Return process descriptor storage to its dedicated object pool.")

XV_ROUTE_DESCRIPTION("/memory/free_stack",
  "撤销指定内核栈区间并释放后备页。",
  "Release the specified kernel stack range and its backing pages.")

XV_ROUTE_DESCRIPTION("/memory/grow_stack",
  "为内核栈向下扩展至所需的映射位置。",
  "Extend the kernel stack mapping downward to the requested position.")

XV_ROUTE_DESCRIPTION("/memory/handle_stack_fault",
  "根据栈范围和访问类型处理内核栈缺页。",
  "Handle a kernel stack fault using its stack range and access type.")

XV_ROUTE_DESCRIPTION("/memory/in_stack_window",
  "判断地址是否位于内核栈虚拟窗口。",
  "Check whether an address is in the kernel stack virtual window.")

XV_ROUTE_DESCRIPTION("/memory/info",
  "报告物理内存总量和空闲量，单位为 KiB。",
  "Report total and free physical memory in KiB.")

XV_ROUTE_DESCRIPTION("/memory/initialize_kernel",
  "依据启动参数和跳板地址初始化内核内存。",
  "Initialize kernel memory from the boot arguments and gateway address.")

XV_ROUTE_DESCRIPTION("/memory/initialize_process_objects",
  "按进程描述符的大小和对齐要求初始化对象池。",
  "Initialize the process object pool for the descriptor size and alignment.")

XV_ROUTE_DESCRIPTION("/memory/kernel_statistics",
  "读取内核页表占用和各级映射统计。",
  "Read page-table memory usage and mapping statistics by level.")

XV_ROUTE_DESCRIPTION("/memory/print_page_table",
  "输出指定页表的调试转储。",
  "Print a diagnostic dump of the requested page table.")

XV_ROUTE_DESCRIPTION("/memory/protect_module",
  "为内核模块里的指定映射范围设置访问权限。",
  "Set permissions on a range in a kernel module mapping.")

XV_ROUTE_DESCRIPTION("/memory/release_page",
  "归还对物理页的一个共享引用。",
  "Drop one shared reference to a physical page.")

XV_ROUTE_DESCRIPTION("/memory/retain_page",
  "增加物理页的共享引用计数。",
  "Acquire a shared reference to a physical page.")

XV_ROUTE_DESCRIPTION("/memory/revoke_page",
  "标记物理页已被撤销，可供映射回收流程处理。",
  "Mark a physical page revoked for the mapping reclamation flow.")

XV_ROUTE_DESCRIPTION("/memory/revoked_pages",
  "读取已经撤销的物理页统计值。",
  "Read the counter for revoked physical pages.")

XV_ROUTE_DESCRIPTION("/memory/stack_margin_mapped",
  "检查内核栈在给定低位地址以下是否留有映射余量。",
  "Check whether mapped stack margin exists below the supplied low address.")

XV_ROUTE_DESCRIPTION("/memory/stack_probe",
  "调用诊断内核启用时的栈地址探测处理器。",
  "Call the stack address probe handler when enabled in diagnostic kernels.")

XV_ROUTE_DESCRIPTION("/memory/trim_stack",
  "回收内核栈低位边界以下不再需要的物理页。",
  "Reclaim unneeded stack backing below the supplied low-water boundary.")

XV_ROUTE_DESCRIPTION("/memory/vm/close_file_mappings",
  "关闭地址空间中的文件映射并释放相应引用。",
  "Close file mappings in the address space and release their references.")

XV_ROUTE_DESCRIPTION("/memory/vm/copy_in",
  "从地址空间的用户虚拟地址复制到内核缓冲区。",
  "Copy bytes from a user virtual address in the address space into a kernel buffer.")

XV_ROUTE_DESCRIPTION("/memory/vm/copy_out",
  "把内核缓冲区的数据复制到地址空间的用户虚拟地址。",
  "Copy bytes from a kernel buffer into a user virtual address in the address space.")

XV_ROUTE_DESCRIPTION("/memory/vm/copy_string",
  "从用户地址复制以 NUL 结尾的字符串，受目标容量限制。",
  "Copy a NUL-terminated string from a user address, bounded by the destination capacity.")

XV_ROUTE_DESCRIPTION("/memory/vm/copy_to",
  "把来源地址空间的用户映射及数据复制到目标地址空间。",
  "Copy user mappings and data from the source address space into the destination.")

XV_ROUTE_DESCRIPTION("/memory/vm/create",
  "建立地址空间的初始页表和线程陷阱帧映射。",
  "Set up an address space's initial page table and thread trap frame mapping.")

XV_ROUTE_DESCRIPTION("/memory/vm/device_mapping",
  "检查地址空间是否已有与给定物理页匹配的设备映射。",
  "Check whether the address space already maps the supplied device pages.")

XV_ROUTE_DESCRIPTION("/memory/vm/enable_concurrency",
  "启用多线程共享地址空间时的并发管理。",
  "Enable concurrency handling for an address space shared by threads.")

XV_ROUTE_DESCRIPTION("/memory/vm/grow_to",
  "按目标地址、权限和分配方式扩展进程内存。",
  "Grow process memory to the target address using the supplied permissions and allocation mode.")

XV_ROUTE_DESCRIPTION("/memory/vm/handle_fault",
  "处理用户地址的读、写或执行缺页并返回结果。",
  "Resolve a user read, write, or execute page fault and return its outcome.")

XV_ROUTE_DESCRIPTION("/memory/vm/load_word",
  "从用户虚拟地址读取一个 32 位无符号值。",
  "Read a 32-bit unsigned value from a user virtual address.")

XV_ROUTE_DESCRIPTION("/memory/vm/map_anonymous",
  "创建匿名用户映射并返回映射地址。",
  "Create an anonymous user mapping and return its address.")

XV_ROUTE_DESCRIPTION("/memory/vm/map_device_pages",
  "把给定物理设备页映射到用户地址空间。",
  "Map the supplied physical device pages into a user address space.")

XV_ROUTE_DESCRIPTION("/memory/vm/map_shared_pages",
  "建立共享页映射，可携带后备对象和最大权限。",
  "Create a shared-page mapping with optional backing and maximum permissions.")

XV_ROUTE_DESCRIPTION("/memory/vm/map_thread_frame",
  "为指定线程槽位映射陷阱帧。",
  "Map a trap frame for the requested thread slot.")

XV_ROUTE_DESCRIPTION("/memory/vm/observed_size",
  "读取供观测或统计使用的地址空间大小。",
  "Read the address-space size for observation or accounting.")

XV_ROUTE_DESCRIPTION("/memory/vm/operation_held",
  "检查当前执行者是否已经持有地址空间操作锁。",
  "Check whether the current execution context already holds the address-space operation lock.")

XV_ROUTE_DESCRIPTION("/memory/vm/page_entry",
  "查询给定用户虚拟地址的页表项值。",
  "Read the page-table entry for a user virtual address.")

XV_ROUTE_DESCRIPTION("/memory/vm/page_table",
  "取得地址空间的根页表指针。",
  "Get the root page-table pointer for an address space.")

XV_ROUTE_DESCRIPTION("/memory/vm/prefault_mappings",
  "提前处理指定用户地址区间和访问模式所需的缺页。",
  "Prefault a user address range for the requested access mode.")

XV_ROUTE_DESCRIPTION("/memory/vm/protect_guard",
  "将指定用户页设为保护页。",
  "Make the specified user page a guard page.")

XV_ROUTE_DESCRIPTION("/memory/vm/protect_mappings",
  "修改用户映射区间的访问权限。",
  "Change the access permissions of a user mapping range.")

XV_ROUTE_DESCRIPTION("/memory/vm/reclaim_inactive_mappings",
  "回收指定地址空间中已经撤销的空闲映射。",
  "Reclaim inactive revoked mappings in the specified address space.")

XV_ROUTE_DESCRIPTION("/memory/vm/refresh_for_user",
  "返回用户态前刷新地址空间所需的映射状态。",
  "Refresh the address-space mapping state before returning to user mode.")

XV_ROUTE_DESCRIPTION("/memory/vm/reset",
  "清空地址空间已有映射和状态。",
  "Reset the address space and clear its mappings.")

XV_ROUTE_DESCRIPTION("/memory/vm/resize",
  "按增量调整进程内存大小，可选立即分配物理页。",
  "Resize process memory by a delta with optional eager physical allocation.")

XV_ROUTE_DESCRIPTION("/memory/vm/sample_access",
  "采样指定用户页范围的访问位，向用户缓冲区输出结果。",
  "Sample accessed bits for a range of user pages and copy the results to a user buffer.")

XV_ROUTE_DESCRIPTION("/memory/vm/size",
  "查询地址空间记录的当前大小。",
  "Read the current size recorded for the address space.")

XV_ROUTE_DESCRIPTION("/memory/vm/swap",
  "交换两个地址空间的映射和相关状态。",
  "Swap mapping state between two address spaces.")

XV_ROUTE_DESCRIPTION("/memory/vm/sync_mappings",
  "同步指定用户地址区间的映射后备数据。",
  "Synchronize mapping backing for a user address range.")

XV_ROUTE_DESCRIPTION("/memory/vm/translate",
  "把用户虚拟地址转换为当前映射的物理页地址。",
  "Translate a user virtual address to the physical page address of its mapping.")

XV_ROUTE_DESCRIPTION("/memory/vm/unmap_device_pages",
  "撤销用户地址空间中的设备页映射。",
  "Remove device-page mappings from a user address space.")

XV_ROUTE_DESCRIPTION("/memory/vm/unmap_shared_pages",
  "撤销指定用户区间的共享页映射。",
  "Remove shared-page mappings from the specified user range.")

XV_ROUTE_DESCRIPTION("/memory/vm/unmap_thread_frame",
  "按线程槽位撤销陷阱帧映射。",
  "Remove the trap frame mapping for a thread slot.")

XV_ROUTE_DESCRIPTION("/memory/vm/user_entry_allowed",
  "检查当前映射状态是否允许重新进入用户态。",
  "Check whether the current mapping state permits reentry to user mode.")
