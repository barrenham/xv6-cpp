// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/trap/arm_deadline",
  "设置本地硬件定时器的绝对截止时刻。",
  "Set the local hardware timer to an absolute deadline.")

XV_ROUTE_DESCRIPTION("/trap/arm_local_timer_earlier",
  "在新截止时刻更早时提前本地定时器。",
  "Move the local timer earlier if the requested deadline precedes the current one.")

XV_ROUTE_DESCRIPTION("/trap/enable_local_interrupts",
  "允许当前 hart 接收本地中断。",
  "Enable local interrupts on the current hart.")

XV_ROUTE_DESCRIPTION("/trap/gateway_page",
  "返回用户态陷阱跳板的页面地址。",
  "Return the page address of the user-mode trap gateway.")

XV_ROUTE_DESCRIPTION("/trap/initialize_hart",
  "为当前 hart 安装内核陷阱入口。",
  "Install the kernel trap entry for the current hart.")

XV_ROUTE_DESCRIPTION("/trap/monotonic_milliseconds",
  "读取平台单调时钟的毫秒值。",
  "Read the platform monotonic clock in milliseconds.")

XV_ROUTE_DESCRIPTION("/trap/return_to_user",
  "通过陷阱返回路径恢复用户态执行。",
  "Resume user-mode execution through the trap return path.")

XV_ROUTE_DESCRIPTION("/trap/scheduler_stack_top",
  "取得当前 hart 的调度器栈顶地址。",
  "Return the top of the current hart's scheduler stack.")

XV_ROUTE_DESCRIPTION("/trap/take_stack_frame",
  "为内核栈取得物理页。普通分配不可用时尝试取用本 hart 的保留页。",
  "Get a physical page for a kernel stack, falling back to the current hart’s reserve when normal allocation is unavailable.")
