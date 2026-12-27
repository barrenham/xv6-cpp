module;
#include "kernel/routing/internal/member_receiver.h"

module xv.ipc;

import xv.kernel_services;
import xv.routes;
import xv.object_routes;


namespace xv::ipc
{
void wire_socket_collector();

void wire_service_routes()
{
  using namespace xv::routes;
  wire_socket_collector();
  ipc_query_local_socket.bind(xv::routes::query_object<LocalSocket>);
  ipc_query_shared_memory.bind(xv::routes::query_object<SharedMemory>);
  ipc_query_message_queue.bind(xv::routes::query_object<MessageQueue>);
  xv::routes::ipc_local_socket.bind(local_socket);
  xv::routes::ipc_socket_pair.bind(socket_pair);
  xv::routes::ipc_release_rights.bind(release_rights);
  xv::routes::ipc_collect_deferred_socket_cycles.bind(collect_deferred_socket_cycles);
  xv::routes::ipc_request_socket_reclamation.bind(request_socket_reclamation);
  xv::routes::ipc_collect_socket_cycles.bind(collect_socket_cycles);
  xv::routes::ipc_reclaim_named_sockets.bind(reclaim_named_sockets);
  xv::routes::ipc_shared_open.bind(shared_open);
  xv::routes::ipc_shared_unlink.bind(shared_unlink);
  xv::routes::ipc_queue_open.bind(queue_open);
  xv::routes::ipc_queue_unlink.bind(queue_unlink);
  xv::routes::ipc_close_endpoint.bind(close_endpoint);
  xv::routes::ipc_local_send.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::send>);
  xv::routes::ipc_local_receive.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::receive>);
  xv::routes::ipc_local_shutdown.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::shutdown>);
  xv::routes::ipc_local_cancel.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::cancel>);
  xv::routes::ipc_local_connected.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::connected>);
  xv::routes::ipc_local_type.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::type>);
  xv::routes::ipc_local_attach_file.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::attach_file>);
  xv::routes::ipc_local_bind_path.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::bind_path>);
  xv::routes::ipc_local_connect_path.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::connect_path>);
  xv::routes::ipc_local_listen.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::listen>);
  xv::routes::ipc_local_accept.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::accept>);
  xv::routes::ipc_local_address.bind(xv::routes::member_receiver<&xv::ipc::LocalSocket::address>);
  xv::routes::ipc_shared_writable.bind(xv::routes::member_receiver<&xv::ipc::SharedMemory::writable>);
  xv::routes::ipc_shared_length.bind(xv::routes::member_receiver<&xv::ipc::SharedMemory::length>);
  xv::routes::ipc_shared_mapping.bind(xv::routes::member_receiver<&xv::ipc::SharedMemory::mapping>);
  xv::routes::ipc_shared_copy.bind(xv::routes::member_receiver<&xv::ipc::SharedMemory::copy>);
  xv::routes::ipc_queue_send.bind(xv::routes::member_receiver<&xv::ipc::MessageQueue::send>);
  xv::routes::ipc_queue_receive.bind(xv::routes::member_receiver<&xv::ipc::MessageQueue::receive>);
  xv::routes::ipc_queue_attributes.bind(xv::routes::member_receiver<&xv::ipc::MessageQueue::attributes>);
  xv::routes::start_socket_collector.bind(xv::ipc::start_socket_collector);
}
}
