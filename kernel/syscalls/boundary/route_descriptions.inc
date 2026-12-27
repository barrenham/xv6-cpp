// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/syscall/initialize",
  "登记并激活内核 ELF 中的启动系统调用插件。",
  "Register and activate the boot system-call plugins in the kernel ELF.")

XV_ROUTE_DESCRIPTION("/syscall/system_call",
  "从当前陷阱上下文取系统调用号，分发到登记的处理器。",
  "Read the system-call number from the current trap context and dispatch it to its registered handler.")
