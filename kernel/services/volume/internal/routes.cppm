module;
#include "kernel/services/volume/modules/partitions/partitions.h"

module xv.volume:internal_routes;
import xv.message_router;

namespace xv::volume::internal
{
inline constinit xv::routes::Request<bool(PartitionProbe &)> scan;
}
