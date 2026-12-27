module;

#include "kernel/core/support/types.h"
#include "kernel/io/characters.h"
#include "kernel/core/support/flow.h"

module xv.process:lifecycle.internal.process;
import :exec;
import :arch;
import :lifecycle;
import xv.memory_routes;
import xv.routes;

import xv.runtime;
import :manager;

namespace xv::process
{

namespace flow = xv::flow;

struct Process::CommitFlow
{
  struct Context
  {
    Process &owner;
    AddressSpace &image;
    unsigned long entry, stack, arguments;
    const char *path;
    unsigned long environment;
    ExecSnapshot *snapshot;
  };

  static void linearize(Context &c) noexcept
  {
    internal::did_exec.send(c.owner);
  }

  static void image(Context &c) noexcept
  {
    xv::routes::vm_swap.send(internal::address_space(c.owner), c.image);
  }

  static void signals(Context &c) noexcept
  {
    internal::reset_exec_signals(c.owner);
  }

  static void registers(Context &c) noexcept
  {
    auto &frame = *c.owner.registers();
    frame.epc = c.entry;
    frame.sp = c.stack;
    frame.tp = 0;
    frame.a1 = c.arguments;
    frame.a2 = c.environment;
  }

  static void name(Context &c) noexcept
  {
    const char *last = c.path;
    for (auto *p = c.path; *p; ++p)
    {
      if (*p == '/')
      {
        last = p + 1;
      }
    }
    auto name = allocate_name(last);
    xv::sync::ScopedLock guard(c.owner.lock);
    c.owner.replace_name(name);
    if (c.snapshot)
      internal::save_exec_snapshot(c.owner, *c.snapshot);
  }
  struct Linearize;
  struct Image;
  struct Signals;
  struct Registers;
  struct Name;
  using Graph = flow::graph<
      Linearize,
      flow::types<flow::node<Linearize, flow::action<&linearize>, flow::go<Image>>,
                  flow::node<Image, flow::action<&image>, flow::go<Signals>>,
                  flow::node<Signals, flow::action<&signals>, flow::go<Registers>>,
                  flow::node<Registers, flow::action<&registers>, flow::go<Name>>,
                  flow::node<Name, flow::action<&name>, flow::stop>>>;
};

xv::characters::Handle Process::allocate_name(const char *label)
{
  xv::characters::Handle name;
  xv::routes::characters_copy_bytes.send(label, 15, name);
  return name;
}

void Process::replace_name(xv::characters::Handle name)
{
  auto previous = name_;
  name_ = name;
  xv::routes::characters_release.send(previous);
}

const char *Process::debug_name() const
{
  return xv::routes::characters_view.send(name_, 0).data;
}

void Process::copy_name(char (&destination)[16]) const
{
  xv::runtime::copy_string(destination, debug_name(), sizeof(destination));
}

unsigned long
Process::trap_frame_address() const {
  return internal::trap_frame_address(*this);
}

bool Process::create_image(AddressSpace &image, bool describe)
{
  return internal::create_process_image(*this, image, describe);
}

void Process::commit_image(AddressSpace &image, unsigned long entry,
                           unsigned long stack, unsigned long arguments,
                           const char *path, unsigned long environment,ExecSnapshot *snapshot)
{
  CommitFlow::Context context{*this, image, entry, stack, arguments, path, environment,snapshot};
  (void)CommitFlow::Graph::run<0>(context);
}
} // namespace xv::process
