XV_ROUTE(drivers, Downward, ethernet_count, unsigned())
XV_ROUTE(drivers, Downward, ethernet_device, xv::io::EthernetDevice &(unsigned))
XV_ROUTE(drivers, Downward, ethernet_receiver, void(xv::io::EthernetReceiver &, unsigned))
XV_ROUTE(drivers, Downward, ethernet_online, bool(const xv::io::EthernetDevice &))
XV_ROUTE(drivers, Downward, ethernet_carrier, bool(const xv::io::EthernetDevice &))
XV_ROUTE(drivers, Downward, ethernet_address, void(const xv::io::EthernetDevice &, unsigned char *))
XV_ROUTE(drivers, Downward, ethernet_transmit, bool(xv::io::EthernetDevice &, void *, unsigned))
XV_ROUTE(drivers, Downward, ethernet_promiscuous, bool(xv::io::EthernetDevice &, bool))
XV_ROUTE(net, Upward, ethernet_receive, void(xv::io::EthernetReceiver &, void *, unsigned))
XV_ROUTE(volume, Upward, publish_disk,
         bool(const char *, unsigned, unsigned, xv::drivers::BlockDevice &))
XV_ROUTE(fs, Upward, publish_character,
         void(const char *, unsigned, unsigned, xv::drivers::CharacterDevice &, unsigned))
XV_ROUTE(fs, Upward, publish_dynamic_character,
         bool(const char *, unsigned, unsigned, unsigned, xv::drivers::CharacterDevice &))
XV_ROUTE(drivers, Downward, console_device, xv::drivers::CharacterDevice &())
XV_ROUTE(drivers, Downward, open_pty, bool(xv::drivers::CharacterDevice **, xv::drivers::CharacterDevice **))
XV_ROUTE(drivers, Downward, open_named_pty, xv::drivers::CharacterDevice *(unsigned))
XV_ROUTE(drivers, Downward, block_capacity, unsigned long(const xv::drivers::BlockDevice &))
XV_ROUTE(drivers, Downward, block_transfer,
         void(xv::drivers::BlockDevice &, xv::drivers::BlockOperation, unsigned long, void *, unsigned))
XV_ROUTE(drivers, Downward, block_flush, void(xv::drivers::BlockDevice &))
XV_ROUTE(drivers, Downward, character_open,
         xv::drivers::CharacterDevice *(xv::drivers::CharacterDevice &, bool))
XV_ROUTE(drivers, Downward, character_read, int(xv::drivers::CharacterDevice &, xv::drivers::IoBuffer, int))
XV_ROUTE(drivers, Downward, character_write, int(xv::drivers::CharacterDevice &, xv::drivers::IoBuffer, int))
XV_ROUTE(drivers, Downward, character_poll, unsigned(xv::drivers::CharacterDevice &, xv::sync::PollTable *))
XV_ROUTE(drivers, Downward, character_ioctl,
         int(xv::drivers::CharacterDevice &, unsigned, xv::drivers::IoBuffer))
XV_ROUTE(drivers, Downward, character_close, void(xv::drivers::CharacterDevice &))
