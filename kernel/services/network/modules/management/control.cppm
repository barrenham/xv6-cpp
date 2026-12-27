module;
#include "kernel/services/network/boundary/abi/netctl.h"
export module xv.net:control;
import :address_configuration;
import :bridge;
import :dhcp;
import :internal_routes;

export namespace xv::net
{
class NetworkManager final
{
public:

  constexpr NetworkManager(InterfaceRegistry &interfaces, RoutingTable &routes,
                           NetworkInterface &loopback, BridgeManager *bridges = nullptr,
                           DhcpManager *dhcp = nullptr)
      : interfaces_(interfaces), routes_(routes), loopback_(loopback),
        addresses_(interfaces, routes, loopback),
        bridge_control_(bridges ? decltype(bridge_control_)::to<&BridgeManager::execute>(*bridges)
                                : decltype(bridge_control_){}),
        dhcp_control_(dhcp ? decltype(dhcp_control_)::to<&DhcpManager::execute>(*dhcp)
                           : decltype(dhcp_control_){})
  {
  }

  int execute(unsigned operation, netctl_request &request);

private:

  struct InspectFlow;
  struct MutationFlow;

  struct ExecuteFlow;

  int inspect(unsigned operation, netctl_request &request);
  int mutate(unsigned operation, const netctl_request &request,
             NetworkInterface &interface);
  InterfaceRegistry &interfaces_;
  RoutingTable &routes_;
  NetworkInterface &loopback_;
  AddressConfiguration addresses_;
  internal::Request<int(unsigned, netctl_request &)> bridge_control_;
  internal::Request<int(unsigned, netctl_request &)> dhcp_control_;
};
} // namespace xv::net
