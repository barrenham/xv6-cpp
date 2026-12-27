module;
#include "kernel/services/network/boundary/abi/netctl.h"
#include "kernel/services/network/boundary/abi/firewall.h"
export module xv.net;
#if defined(XV_NET_CONTRACT_TEST)
export import :filter_hook;
export import :socket;
export import :ethernet_interface;
export import :loopback;
export import :tunnel;
export import :bridge;
export import :control;
export import :dhcp;
export
#else
import :filter_hook;
import :socket;
import :ethernet_interface;
import :loopback;
import :tunnel;
import :bridge;
import :control;
import :dhcp;
#endif
namespace xv::net
{
void initialize(NetworkSetup *setup = nullptr);
int firewall_control(unsigned operation, firewall_request &request);
int control(unsigned operation, netctl_request &request);
const InterfaceRegistry &interfaces();
const RoutingTable &routing_table();
void timer_tick();
unsigned long next_timer_deadline();
void start_timer_worker();
}

export namespace xv::net
{
void wire_kernel_routes();
} // namespace xv::net
