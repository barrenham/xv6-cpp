module;
#include "kernel/services/network/boundary/abi/netctl.h"
#include "kernel/services/network/boundary/abi/firewall.h"
export module xv.net;
#if defined(XV_NET_CONTRACT_TEST)
export import :firewall_api;
export import :socket;
export import :interfaces_api;
export import :bridge;
export import :control;
export import :dhcp;
export
#else
import :firewall_api;
import :interfaces_api;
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
