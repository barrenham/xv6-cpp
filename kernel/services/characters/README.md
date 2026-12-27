# 字符模块

`xv.characters` 是内核顶层服务。各模块通过 `/characters` 路由申请、共享和释放运行时字符串。字符模块保存存储布局，调用者只保存不可变字符串的 `Handle`。内存服务提供小对象和独立页。长字符串按需使用多页，读取时以片段返回。

| 路径 | 契约 |
|---|---|
| `/characters/create` | 从指定编码和显式字节长度创建字符串，成功时返回一个拥有引用。文本统一保存为 UTF-8。`Bytes` 保留原始字节，供文件名、IPC 名称等字节接口使用。 |
| `/characters/copy_bytes` | 从 C 字符串复制至第一个 NUL 或给定上限，适合接收固定大小 ABI 字段。 |
| `/characters/join` | 合并一组字节片段，按原样保留每段中的分隔符，用于执行快照等分段数据。 |
| `/characters/retain`、`/characters/release` | 共享和归还引用。调用者在复制引用时须持有有效引用或获得原持有者的同步保护。句柄只在引用存续期间有效。 |
| `/characters/size` | 返回总字节数。大小支持嵌入的 NUL。 |
| `/characters/view` | 从字节偏移借用连续片段，片段的生命期受调用者持有的引用保护。只有末尾片段之后有附加终止 NUL。 |
| `/characters/transcode` | 转码至调用方提供的独立缓冲区。传空输出指针可查询所需字节数。容量不足时返回所需空间，输出保持原样。两次扫描期间调用方持有并保持输入稳定。 |

驱动管理在启动时将 UTF-8、UTF-16LE、UTF-16BE、UTF-32LE、UTF-32BE、GB2312、GBK 和 GB18030 登记为 `charset` 插件。UTF-16 和 UTF-32 的字节序由编码标识决定，BOM 按相应的 Unicode 字符处理。GB 映射表由构建时的 Python 标准编解码器生成。内核在转换时拒绝非法序列，并对目标字符集无法表示的字符返回独立错误。

在系统中用 `ls /kpaths/characters` 查看服务入口，用 `pluginctl list` 查看已激活的字符集驱动。

接口值类型定义在 [characters.h](../../io/characters.h)。后续字符集可在 [驱动编解码器](../../drivers/modules/charset/) 中新增，继续走驱动管理的登记与编解码路由。
