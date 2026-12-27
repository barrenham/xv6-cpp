// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/characters/copy_bytes",
  "在给定上限内复制以 NUL 结尾的字节串，并返回一个拥有引用的句柄。",
  "Copy a NUL-terminated byte string up to the limit and return an owned handle.")

XV_ROUTE_DESCRIPTION("/characters/create",
  "从指定编码创建不可变字符串。文本转为 UTF-8，Bytes 保留原始字节。",
  "Create an immutable string from the specified encoding, converting text to UTF-8 and preserving raw Bytes.")

XV_ROUTE_DESCRIPTION("/characters/join",
  "按顺序拼接多个字节片段，保留嵌入的 NUL。",
  "Join byte spans in order, preserving embedded NUL bytes.")

XV_ROUTE_DESCRIPTION("/characters/release",
  "归还一个字符串引用，最后一个引用释放后回收存储。",
  "Drop a string reference and reclaim storage when its final owner releases it.")

XV_ROUTE_DESCRIPTION("/characters/retain",
  "为仍有效的字符串句柄取得一个共享引用。",
  "Acquire another reference to a live string handle.")

XV_ROUTE_DESCRIPTION("/characters/size",
  "返回字符串的总字节数，包含嵌入的 NUL。",
  "Return the string length in bytes, including embedded NUL bytes.")

XV_ROUTE_DESCRIPTION("/characters/transcode",
  "把输入从源编码转换为目标编码。输出指针为空时返回所需字节数。",
  "Convert input from one encoding to another. A null output pointer queries the required byte count.")

XV_ROUTE_DESCRIPTION("/characters/view",
  "从给定字节偏移借用一段连续的字符串数据。",
  "Borrow the contiguous part of a string at the requested byte offset.")
