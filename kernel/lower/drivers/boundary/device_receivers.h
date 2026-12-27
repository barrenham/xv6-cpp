#pragma once

namespace xv::drivers::detail
{
inline void wire_storage_operations()
{
  using namespace xv::routes;
  block_capacity.bind([](const xv::drivers::BlockDevice &device) { return device.capacity_sectors(); });
  block_transfer.bind([](xv::drivers::BlockDevice &device, xv::drivers::BlockOperation operation,
                          unsigned long sector, void *data, unsigned count) {
    device.transfer(operation, sector, data, count);
  });
  block_flush.bind([](xv::drivers::BlockDevice &device) { device.flush(); });
  character_open.bind([](xv::drivers::CharacterDevice &device, bool nonblocking) {
    return device.open(nonblocking);
  });
  character_read.bind([](xv::drivers::CharacterDevice &device, xv::drivers::IoBuffer buffer, int count) {
    return device.read(buffer, count);
  });
  character_write.bind([](xv::drivers::CharacterDevice &device, xv::drivers::IoBuffer buffer, int count) {
    return device.write(buffer, count);
  });
  character_poll.bind([](xv::drivers::CharacterDevice &device, xv::sync::PollTable *table) {
    return device.poll(table);
  });
  character_ioctl.bind([](xv::drivers::CharacterDevice &device, unsigned request, xv::drivers::IoBuffer buffer) {
    return device.ioctl(request, buffer);
  });
  character_close.bind([](xv::drivers::CharacterDevice &device) { device.close(); });
}


inline void wire_ethernet_operations()
{
  using namespace xv::routes;
  ethernet_online.bind([](const xv::io::EthernetDevice &device) { return device.online(); });
  ethernet_carrier.bind([](const xv::io::EthernetDevice &device) { return device.carrier(); });
  ethernet_address.bind([](const xv::io::EthernetDevice &device, unsigned char *destination) {
    device.mac_address(destination);
  });
  ethernet_transmit.bind([](xv::io::EthernetDevice &device, void *page, unsigned length) {
    return device.transmit(page, length);
  });
  ethernet_promiscuous.bind([](xv::io::EthernetDevice &device, bool enable) {
    return device.promiscuous(enable);
  });
}
}
