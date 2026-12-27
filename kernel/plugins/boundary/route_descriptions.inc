// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/plugins/add",
  "登记插件的类型、名称、版本和加载阶段，返回插件句柄。",
  "Register a plugin's type, name, version and loading phase, returning its handle.")

XV_ROUTE_DESCRIPTION("/plugins/begin",
  "检查插件依赖后开始一次激活操作并返回操作凭证。",
  "Begin a plugin activation after checking its dependencies and return the operation token.")

XV_ROUTE_DESCRIPTION("/plugins/complete",
  "用激活结果完成对应的插件操作。",
  "Complete a plugin activation with its success or failure result.")

XV_ROUTE_DESCRIPTION("/plugins/deactivate",
  "把已激活插件恢复到已登记状态。",
  "Return an active plugin to the registered state.")

XV_ROUTE_DESCRIPTION("/plugins/event_after",
  "读取给定事件序号之后的插件生命周期事件。",
  "Read a plugin lifecycle event after the supplied sequence number.")

XV_ROUTE_DESCRIPTION("/plugins/info",
  "按序号读取插件的元数据和状态。",
  "Read plugin metadata and state by index.")

XV_ROUTE_DESCRIPTION("/plugins/initialize",
  "初始化插件登记表和生命周期事件主题。",
  "Initialize the plugin registry and lifecycle event topic.")

XV_ROUTE_DESCRIPTION("/plugins/ready",
  "检查插件句柄当前是否处于激活状态。",
  "Check whether the plugin handle is currently active.")

XV_ROUTE_DESCRIPTION("/plugins/remove",
  "移除没有正在执行激活操作的插件登记。",
  "Remove a plugin registration that has no activation in progress.")
