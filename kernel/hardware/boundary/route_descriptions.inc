// Full path, Simplified Chinese description, English description.

XV_ROUTE_DESCRIPTION("/hardware/cpu_info",
  "查询指定 hart 的硬件信息。",
  "Query hardware information for the requested hart.")

XV_ROUTE_DESCRIPTION("/hardware/description",
  "借用由设备树解析得到的硬件资源描述。",
  "Borrow the hardware resource description parsed from the device tree.")

XV_ROUTE_DESCRIPTION("/hardware/discover",
  "解析并验证启动设备树，建立硬件清单。",
  "Parse and validate the boot device tree to build the hardware inventory.")

XV_ROUTE_DESCRIPTION("/hardware/enable_pci_function",
  "验证 PCI 功能标识并启用其配置。",
  "Validate a PCI function identity and enable its configuration.")

XV_ROUTE_DESCRIPTION("/hardware/pci_interrupt",
  "根据 PCI 槽位、功能号和引脚查询 IRQ。",
  "Resolve an IRQ from a PCI slot, function and interrupt pin.")
