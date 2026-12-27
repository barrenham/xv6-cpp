// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/interrupts/external_interrupt",
  "从 PLIC 领取外部 IRQ，分发后向控制器确认完成。",
  "Claim an external IRQ from the PLIC, dispatch it, then acknowledge completion.")

XV_ROUTE_DESCRIPTION("/interrupts/initialize",
  "配置 PLIC 并根据设备资源建立 IRQ 线路表。",
  "Configure the PLIC and build the IRQ source table from device resources.")

XV_ROUTE_DESCRIPTION("/interrupts/initialize_hart",
  "初始化指定 hart 的 PLIC 上下文并启用已发现的线路。",
  "Initialize the hart's PLIC context and enable discovered IRQ lines.")

XV_ROUTE_DESCRIPTION("/interrupts/register",
  "为一条 IRQ 线路登记驱动绑定并返回登记凭证。",
  "Register a driver binding on an IRQ line and return its registration handle.")

XV_ROUTE_DESCRIPTION("/interrupts/unregister",
  "摘除 IRQ 登记，等待在途分发完成后回收登记。",
  "Remove an IRQ registration and reclaim it after in-flight delivery completes.")
