// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/sandbox/attach",
  "登记进程的沙箱归属，继承父进程沙箱，无父进程时使用默认沙箱。",
  "Register a process in its parent’s sandbox, or in the default sandbox if it has no parent.")

XV_ROUTE_DESCRIPTION("/sandbox/authorize",
  "检查沙箱是否允许当前操作及其相关资源。",
  "Check whether a sandbox permits an operation on the supplied resource.")

XV_ROUTE_DESCRIPTION("/sandbox/detach",
  "移除任务组的沙箱成员记录。",
  "Remove a task group's sandbox membership record.")

XV_ROUTE_DESCRIPTION("/sandbox/initialize",
  "建立沙箱管理状态和默认沙箱。",
  "Initialize sandbox management and the default sandbox.")

XV_ROUTE_DESCRIPTION("/sandbox/inspect",
  "读取指定进程的沙箱归属和限制。",
  "Read the sandbox membership and restrictions for a process.")

XV_ROUTE_DESCRIPTION("/sandbox/restrict",
  "为指定进程收紧沙箱限制。",
  "Tighten sandbox restrictions for the specified process.")
