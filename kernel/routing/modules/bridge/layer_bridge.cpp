module xv.layer_bridge;

import xv.routes;
import xv.lower_messages;

namespace xv::bridge
{
namespace
{
void
forward_network_change(unsigned slot, bool present)
{
  xv::routes::network_device_changed.publish(slot, present);
}
} // namespace

void
initialize()
{
  xv::lower_messages::network_device_changed.subscribe(forward_network_change);
}

} // namespace xv::bridge
