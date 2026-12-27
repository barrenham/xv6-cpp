// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/scheduler/create_task",
  "为进程执行实体创建调度记录。",
  "Create a scheduler record for a process execution entity.")

XV_ROUTE_DESCRIPTION("/scheduler/destroy_task",
  "销毁已经退出调度队列的任务记录。",
  "Destroy a task record after it has left the scheduler queues.")

XV_ROUTE_DESCRIPTION("/scheduler/enter",
  "进入当前 hart 的调度循环。",
  "Enter the scheduling loop for the current hart.")

XV_ROUTE_DESCRIPTION("/scheduler/initialize",
  "初始化调度器并激活启动时选定的调度策略。",
  "Initialize the scheduler and activate the boot-selected policy.")

XV_ROUTE_DESCRIPTION("/scheduler/install",
  "安装带名称、策略类型和时间片的运行时调度配置。",
  "Install a named runtime scheduler profile with a policy type and time quantum.")

XV_ROUTE_DESCRIPTION("/scheduler/pin_task",
  "设置任务的 hart 亲和性。",
  "Set a task's hart affinity.")

XV_ROUTE_DESCRIPTION("/scheduler/profile",
  "按配置编号切换到指定调度配置，或移除该配置。",
  "Activate or remove a runtime scheduler profile by ID.")

XV_ROUTE_DESCRIPTION("/scheduler/runnable",
  "把指定任务标为可运行并提交就绪队列。",
  "Make the specified task runnable and enqueue it.")

XV_ROUTE_DESCRIPTION("/scheduler/select",
  "根据策略编号切换当前内置调度策略。",
  "Switch to the built-in scheduler policy with the requested ID.")

XV_ROUTE_DESCRIPTION("/scheduler/status",
  "读取当前调度策略及队列、运行和切换统计。",
  "Read the scheduler policy and queue, runtime and switch statistics.")

XV_ROUTE_DESCRIPTION("/scheduler/task_retirable",
  "检查调度任务是否已经离开就绪队列。",
  "Check whether the task is no longer queued by the scheduler.")

XV_ROUTE_DESCRIPTION("/scheduler/tick",
  "处理当前任务的调度节拍并判断是否应抢占。",
  "Process a scheduler tick for the running task and determine whether to preempt.")

XV_ROUTE_DESCRIPTION("/scheduler/wake_epoch",
  "读取可供空闲 hart 检测工作到达的唤醒代数。",
  "Read the wake generation used by idle harts to detect newly available work.")
