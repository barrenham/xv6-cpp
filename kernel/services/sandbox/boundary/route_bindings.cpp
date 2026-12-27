module;
#include "kernel/io/sandbox.h"
#include "kernel/services/sandbox/boundary/operation.h"

module xv.sandbox;
import :manager;
import xv.routes;

namespace xv::sandbox
{
namespace
{
constinit Manager manager;
}

void initialize()
{
  manager.initialize();
}

void wire_routes()
{
  xv::routes::sandbox_initialize.bind(initialize);
  xv::routes::sandbox_attach.bind([](int pid, int parent) { return manager.attach(pid, parent); });
  xv::routes::sandbox_detach.bind([](int pid) { manager.detach(pid); });
  xv::routes::sandbox_authorize.bind([](int pid, sandbox_abi::Operation operation, unsigned long number) {
    return manager.authorize(pid, operation, number);
  });
  xv::routes::sandbox_inspect.bind([](int pid, sandbox_abi::Info &info) {
    return manager.inspect(pid, info);
  });
  xv::routes::sandbox_restrict.bind([](int pid, const sandbox_abi::Denials &rules) {
    return manager.restrict(pid, rules);
  });
}
}
