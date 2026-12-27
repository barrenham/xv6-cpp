// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/storage/acquire",
  "按卷名申请块范围租约，返回容量和写入能力。",
  "Acquire a named volume's block-range lease and return its capacity and write capability.")

XV_ROUTE_DESCRIPTION("/storage/enumerate",
  "按序号枚举整盘和分区卷的元数据。",
  "Enumerate metadata for whole-disk and partition volumes by index.")

XV_ROUTE_DESCRIPTION("/storage/flush",
  "通过租约同步卷的待写数据。",
  "Synchronize pending volume writes through its lease.")

XV_ROUTE_DESCRIPTION("/storage/flush_raw",
  "按卷编号同步该卷所在块设备的待写数据。",
  "Flush pending block-device writes for the volume identified by its ID.")

XV_ROUTE_DESCRIPTION("/storage/initialize",
  "初始化卷登记表及分区扫描入口。",
  "Initialize the volume registry and partition scan endpoint.")

XV_ROUTE_DESCRIPTION("/storage/lookup_device",
  "根据主次设备号查询卷的信息。",
  "Look up volume metadata by major and minor device numbers.")

XV_ROUTE_DESCRIPTION("/storage/read_raw",
  "按卷编号从指定扇区读取原始数据。",
  "Read raw data at the requested sector of the volume identified by its ID.")

XV_ROUTE_DESCRIPTION("/storage/release",
  "归还卷的块范围租约。",
  "Release a volume's block-range lease.")

XV_ROUTE_DESCRIPTION("/storage/transfer",
  "在租约许可的块范围内执行读写，并换算为磁盘扇区偏移。",
  "Read or write within a leased range, translating volume offsets to disk sectors.")

XV_ROUTE_DESCRIPTION("/volume/publish_disk",
  "发布整盘设备并扫描、登记可识别的分区。",
  "Publish a whole-disk device and discover and register recognized partitions.")
