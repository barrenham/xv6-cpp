# 进程调度

`xv.scheduler` 在启动时装配到内核路由器，拥有就绪队列、策略、CPU 亲和性和每核唤醒计数。

| 目录 | 职责 |
| --- | --- |
| [boundary](boundary/) | 启动装配入口 |
| [internal](internal/) | 路由绑定 |
| [modules/task](modules/task/) | 调度任务记录 |
| [modules/runtime](modules/runtime/) | 调度循环 |
| [modules/queues](modules/queues/) | 就绪队列和策略记账 |
| [modules/policies](modules/policies/) | CFS、轮转和多级反馈策略 |

进程模块通过 `scheduler_create_task` 获取不透明调度句柄。
`scheduler_runnable` 通知调度器任务已可调度。调度器检查 CPU 亲和性并选中任务，通过 `process_execution_dispatch` 请求进程模块接管。调度器在请求前开始记账，在请求返回后结束记账。派发引用在记账结束前固定调度任务，同一任务的后续派发等到这一引用对应的派发结束。
[进程执行模块](../process/modules/arch/execution.cpp) 拥有进程锁、运行状态和上下文切换。
任务退出后，进程模块通过 `scheduler_destroy_task` 归还句柄。调度器在最后一个引用释放时回收记录。

所有 hart 共用一种调度策略。调度器释放队列锁后发布派发请求。进程模块负责取得进程锁、核对状态并在上下文切换中交接锁。
运行时可以用 `routectl list scheduler` 查看路由，用 `schedctl show` 查看当前策略。
详见[调度设计](../../../docs/scheduling.md)。
