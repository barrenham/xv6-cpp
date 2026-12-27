module;
#include "kernel/core/support/types.h"
#include "kernel/services/filesystem/boundary/abi/stat.h"
#include "user/runtime/user.h"
#include "kernel/services/filesystem/boundary/abi/userfs_protocol.h"
#include "user/fs/sdk/include/xvfs/control.h"
module xv.userfs;

namespace userfs
{
namespace
{
thread_local xv::userfs::RequestContext request_context;
}

const xv::userfs::RequestContext &
current_context() {
  return request_context;
}
void
dispatch(xv::userfs::Message &m, Backend &backend, void *bulk, unsigned capacity) {
  auto previous = request_context;
  request_context = m.context;
  dispatch_request(m, backend, bulk, capacity);
  request_context = previous;
}
} // namespace userfs
