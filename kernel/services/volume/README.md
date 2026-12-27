# 卷管理

卷管理是独立的上层模块。下层整盘驱动绑定设备后，通过桥接路由 `publish_disk` 发布整盘。卷管理识别 GPT、MBR 主分区和 EBR 逻辑分区，将整盘与分区注册为卷。GPT 校验主表和备份表的头部及分区项校验和。扫描会丢弃越界、相互重叠或损坏的分区表。[GPT 格式规范](https://uefi.org/specs/UEFI/2.11/05_GUID_Partition_Table_Format.html)

FS 使用上层路由 `volume_acquire` 获取卷租约，经 `volume_transfer`、`volume_flush` 和 `volume_release` 操作租约。卷管理将卷内扇区换算成父盘扇区，通过上下层桥接调用 `block_transfer`、`block_flush`。同盘上互不重叠的分区可以同时挂载，整盘和它的分区不能同时持有租约。FS 的块缓存按租约区分数据，释放并重新取得租约时会重新读取块。

devfs 和 procfs 通过 FS 的资源查询列出整盘和分区。设备节点提供只读原始访问。分区盘的整盘租约也只读，防止已登记的分区布局被整盘写入改动。分区表在整盘发布时扫描，在线分区表编辑和重扫尚未提供。

在 xv6 中挂载已有文件系统的分区：

```sh
mkdir /mnt
mount -t ext3 -s /dev/vdb1 /mnt
cat /proc/partitions
routectl list volume
```

从分区启动时，在引导包的 `boot.cfg` 设置 `root_source=/dev/vda1` 并重新打包引导包。保留 `root=auto` 可自动识别所选卷上的 ext3 或 xv6。
