# 内存管理服务

内存模块管理物理页、内核对象、内核栈和用户地址空间。进程管理负责把地址空间与进程或线程关联，内存模块负责建立、复制、修改和释放关联的映射。[地址空间接口](modules/address_space/internal/api.cppm) · [内存服务实现](boundary/service.cpp)

`mmap` 的匿名页由内存模块申请。文件或共享内存映射的调用端传入后备对象，内存模块负责虚拟地址、权限和缺页填充。`sbrk`、写时复制和 `exec` 装载使用同一服务。下层入口通过上下层通信模块转交请求。`routectl list memory` 显示运行时路由和订阅状态。[路由定义](../../routing/boundary/contracts/memory_routes.cppm)

内存模块复用现有的物理页分配器、slab 和页表实现。地址空间变更通过路由通知进程模块协调各 hart；物理页回收通过路由向文件系统申请释放缓存。[底层内存实现](../../core/memory/)
