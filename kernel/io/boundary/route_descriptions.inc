// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/io/object/capability",
  "查询指定 I/O 对象是否实现了某个能力接口。",
  "Query whether an I/O object supports the requested capability interface.")

XV_ROUTE_DESCRIPTION("/io/object/close",
  "关闭 I/O 对象实例。",
  "Close the I/O object.")

XV_ROUTE_DESCRIPTION("/io/object/device_control",
  "通过设备控制能力执行 ioctl 类命令。",
  "Execute an ioctl-style command through the device-control capability.")

XV_ROUTE_DESCRIPTION("/io/object/executable_image",
  "查询 I/O 对象提供的可执行映像接口。",
  "Query the executable-image interface associated with an I/O object.")

XV_ROUTE_DESCRIPTION("/io/object/filesystem_control",
  "通过对象的文件系统控制能力派发扩展命令。",
  "Dispatch an extension command through the object's filesystem-control capability.")

XV_ROUTE_DESCRIPTION("/io/object/getdents64",
  "把目录项写入调用方的 64 位目录记录缓冲区。",
  "Read directory entries into the caller's 64-bit directory record buffer.")

XV_ROUTE_DESCRIPTION("/io/object/poll",
  "查询 I/O 对象当前的就绪事件，可登记等待。",
  "Query I/O readiness and optionally register a waiter.")

XV_ROUTE_DESCRIPTION("/io/object/position",
  "读取 I/O 对象的当前位置。",
  "Read the current position of an I/O object.")

XV_ROUTE_DESCRIPTION("/io/object/read",
  "调用 I/O 对象的读取操作。",
  "Read from an I/O object into the supplied buffer.")

XV_ROUTE_DESCRIPTION("/io/object/resize",
  "请求 I/O 对象调整数据长度。",
  "Request a new data length for an I/O object.")

XV_ROUTE_DESCRIPTION("/io/object/seek",
  "按给定起点和偏移调整 I/O 位置。",
  "Move the I/O position using the supplied origin and offset.")

XV_ROUTE_DESCRIPTION("/io/object/stat",
  "读取 I/O 对象的元数据。",
  "Read metadata for an I/O object.")

XV_ROUTE_DESCRIPTION("/io/object/sync",
  "请求 I/O 对象同步待写数据。",
  "Request synchronization of pending I/O object writes.")

XV_ROUTE_DESCRIPTION("/io/object/write",
  "把缓冲区的数据交给 I/O 对象写入。",
  "Write buffer data to an I/O object.")
