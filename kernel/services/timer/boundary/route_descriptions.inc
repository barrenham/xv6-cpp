// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/timer/arm_hart",
  "为当前 hart 设置下一次定时中断。",
  "Arm the next timer interrupt on the current hart.")

XV_ROUTE_DESCRIPTION("/timer/clock_ticks",
  "读取内核的高精度单调时钟计数。",
  "Read the kernel's high-resolution monotonic clock ticks.")

XV_ROUTE_DESCRIPTION("/timer/initialize",
  "初始化定时服务及其等待时钟。",
  "Initialize the timer service and its wait clock.")

XV_ROUTE_DESCRIPTION("/timer/interrupt",
  "处理定时器中断并推进计时状态。",
  "Handle a timer interrupt and advance timekeeping state.")

XV_ROUTE_DESCRIPTION("/timer/pause",
  "令调用任务等待指定的时间量。",
  "Pause the calling task for the requested interval.")

XV_ROUTE_DESCRIPTION("/timer/uptime",
  "返回系统启动以来的节拍数。",
  "Return the number of ticks since boot.")
