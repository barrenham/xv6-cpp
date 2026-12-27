module;
#include "kernel/io/ethernet.h"
export module xv.drivers:network;
export namespace xv::drivers
{
using xv::ethernet::EthernetDevice;
using xv::ethernet::EthernetReceiver;
unsigned network_device_count();
EthernetDevice &network_device(unsigned index = 0);
void initialize_network(EthernetReceiver &receiver, unsigned index = 0);
}
