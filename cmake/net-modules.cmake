function(xv_add_net_modules target)
  set(module_root "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../kernel/services/network")

  target_sources(${target} PRIVATE FILE_SET net_modules TYPE CXX_MODULES
    BASE_DIRS "${module_root}" FILES
    "${module_root}/boundary/net.cppm"

    "${module_root}/modules/platform/internal/api.cppm"
    "${module_root}/internal/api.cppm"

    "${module_root}/modules/arp/internal/api.cppm"
    "${module_root}/modules/arp/flows/flows.cppm"
    "${module_root}/modules/arp/flows/request.cppm"

    "${module_root}/modules/bridge/internal/api.cppm"
    "${module_root}/modules/bridge/forward/flow.cppm"
    "${module_root}/modules/bridge/manager/flows.cppm"

    "${module_root}/modules/dhcp/internal/api.cppm"
    "${module_root}/modules/dhcp/flows/codec.cppm"
    "${module_root}/modules/dhcp/flows/command.cppm"
    "${module_root}/modules/dhcp/flows/options.cppm"
    "${module_root}/modules/dhcp/flows/receive.cppm"
    "${module_root}/modules/dhcp/flows/timing.cppm"
    "${module_root}/modules/dhcp/lease.cppm"
    "${module_root}/modules/dhcp/message.cppm"

    "${module_root}/modules/ethernet/internal/api.cppm"
    "${module_root}/modules/ethernet/flows/encapsulation.cppm"
    "${module_root}/modules/ethernet/flows/flows.cppm"
    "${module_root}/shared/port.cppm"

    "${module_root}/modules/firewall/filter.cppm"
    "${module_root}/modules/firewall/internal/api.cppm"
    "${module_root}/modules/firewall/flows/accept.cppm"
    "${module_root}/modules/firewall/hook.cppm"

    "${module_root}/modules/icmp/flows/reply.cppm"
    "${module_root}/modules/icmp/internal/api.cppm"

    "${module_root}/modules/interfaces/address/flows.cppm"
    "${module_root}/modules/interfaces/internal/api.cppm"
    "${module_root}/modules/interfaces/address/remove.cppm"
    "${module_root}/modules/interfaces/address_configuration.cppm"
    "${module_root}/shared/configuration.cppm"
    "${module_root}/modules/interfaces/ethernet/flows.cppm"
    "${module_root}/modules/interfaces/ethernet_interface.cppm"
    "${module_root}/shared/interface.cppm"
    "${module_root}/modules/interfaces/loopback.cppm"
    "${module_root}/modules/interfaces/loopback/flows.cppm"
    "${module_root}/modules/interfaces/registry/flows.cppm"
    "${module_root}/modules/interfaces/registry/updates.cppm"
    "${module_root}/modules/interfaces/tunnel.cppm"
    "${module_root}/modules/interfaces/tunnel/flows.cppm"
    "${module_root}/modules/interfaces/tunnel/protocol.cppm"

    "${module_root}/modules/ipv4/flows/receive.cppm"
    "${module_root}/modules/ipv4/flows/send.cppm"
    "${module_root}/modules/ipv4/internal/api.cppm"
    "${module_root}/modules/ipv4/reassembly.cppm"
    "${module_root}/modules/ipv4/reassembly/accept.cppm"

    "${module_root}/modules/management/internal/api.cppm"
    "${module_root}/modules/management/flows/details.cppm"
    "${module_root}/modules/management/flows/execute.cppm"

    "${module_root}/modules/routing/flows/lookup.cppm"
    "${module_root}/modules/routing/flows/transactions.cppm"
    "${module_root}/modules/routing/internal/api.cppm"

    "${module_root}/modules/socket/registry.cppm"
    "${module_root}/modules/socket/internal/api.cppm"
    "${module_root}/modules/socket/registry/create.cppm"
    "${module_root}/modules/socket/registry/flows.cppm"
    "${module_root}/boundary/socket_contract.cppm"
    "${module_root}/modules/socket/tcp/incoming.cppm"
    "${module_root}/modules/socket/tcp/io.cppm"
    "${module_root}/modules/socket/tcp/lifecycle.cppm"
    "${module_root}/modules/socket/tcp/options.cppm"
    "${module_root}/modules/socket/tcp/reliability.cppm"
    "${module_root}/modules/socket/tcp/sender.cppm"
    "${module_root}/modules/socket/tcp_socket.cppm"
    "${module_root}/modules/socket/udp/edges.cppm"
    "${module_root}/modules/socket/udp/flows.cppm"
    "${module_root}/modules/socket/udp_socket.cppm"

    "${module_root}/modules/transport/algorithms/buffers.cppm"
    "${module_root}/modules/transport/internal/api.cppm"
    "${module_root}/modules/transport/algorithms/flows.cppm"
    "${module_root}/modules/transport/congestion.cppm"
    "${module_root}/modules/transport/retransmission_timer.cppm"
    "${module_root}/modules/transport/stream_buffer.cppm"
    "${module_root}/modules/transport/tcp.cppm"
    "${module_root}/modules/transport/tcp_protocol/receive.cppm"
    "${module_root}/modules/transport/tcp_protocol/transmit.cppm"
    "${module_root}/modules/transport/udp.cppm"
    "${module_root}/modules/transport/udp/flows.cppm"

    "${module_root}/shared/address.cppm"
    "${module_root}/shared/packet.cppm"
    "${module_root}/shared/wire.cppm")
  target_sources(${target} PRIVATE
    "${module_root}/internal/assembly.cpp"

    "${module_root}/modules/arp/arp.cpp"

    "${module_root}/modules/bridge/bridge.cpp"
    "${module_root}/modules/bridge/manager.cpp"

    "${module_root}/modules/dhcp/client.cpp"
    "${module_root}/modules/dhcp/lease.cpp"
    "${module_root}/modules/dhcp/message.cpp"

    "${module_root}/modules/ethernet/ethernet.cpp"

    "${module_root}/modules/firewall/filter.cpp"

    "${module_root}/modules/icmp/icmp.cpp"

    "${module_root}/modules/interfaces/address_configuration.cpp"
    "${module_root}/modules/interfaces/configuration.cpp"
    "${module_root}/modules/interfaces/ethernet_interface.cpp"
    "${module_root}/modules/interfaces/interface.cpp"
    "${module_root}/modules/interfaces/loopback.cpp"
    "${module_root}/modules/interfaces/tunnel.cpp"

    "${module_root}/modules/ipv4/ipv4.cpp"
    "${module_root}/modules/ipv4/reassembly.cpp"

    "${module_root}/modules/management/control.cpp"

    "${module_root}/modules/routing/routing.cpp"

    "${module_root}/modules/socket/inet_socket.cpp"
    "${module_root}/modules/socket/registry.cpp"
    "${module_root}/modules/socket/tcp_receiver.cpp"
    "${module_root}/modules/socket/tcp_sender.cpp"
    "${module_root}/modules/socket/tcp_socket.cpp"
    "${module_root}/modules/socket/udp_socket.cpp"

    "${module_root}/modules/transport/algorithms.cpp"
    "${module_root}/modules/transport/tcp_protocol.cpp"
    "${module_root}/modules/transport/udp.cpp"

    "${module_root}/shared/packet.cpp")
endfunction()
