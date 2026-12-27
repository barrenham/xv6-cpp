module;
#include "kernel/core/support/placement_new.hpp"
#include "kernel/hardware/boundary/device_tree.h"
#include "kernel/io/interrupt_routes.h"

module xv.interrupts;

import :plic;
import :router;
import xv.routes;
import xv.memory_routes;
import xv.print;

namespace xv::interrupts
{
[[noreturn]] void fail(const char *message) { xv::print::panic(message); }

namespace
{
struct Registration : xv::interrupt_abi::Registration
{
  explicit Registration(void *binding) : cookie(binding) {}
  InterruptRouter::Handler handler;
  void *cookie;
};

constinit Plic plic(0);
constinit InterruptRouter::Source interrupt_sources[xv::hardware::MaxDevices]{};
constinit InterruptRouter router(plic);

void
initialize() {
  const auto &tree = xv::routes::hardware_description.send();
  plic.configure(tree.plic.address, tree.supervisor_contexts, xv::hardware::MaxHarts);
  unsigned count = 0;
  auto include = [&](unsigned irq) {
    if (!irq || irq > tree.interrupt_sources)
    {
      return;
    }
    for (unsigned j = 0; j < count; ++j)
    {
      if (interrupt_sources[j].irq == irq)
      {
        return;
      }
    }
    if (count == xv::hardware::MaxDevices)
    {
      xv::print::panic("IRQ route capacity");
    }
    interrupt_sources[count++].irq = irq;
  };
  unsigned irq;
  for (unsigned i = 0; xv::routes::drivers_resource_irq.send(i, irq); ++i)
    include(irq);
  if (tree.pci.configuration.bytes)
  {
    for (unsigned slot = 0; slot < 32; ++slot)
    {
      for (unsigned pin = 1; pin <= 4; ++pin)
      {
        include(xv::routes::hardware_pci_interrupt.send(slot, 0, pin));
      }
    }
  }
  router.configure(interrupt_sources, count);
  router.initialize();
}

void
handle_external_interrupt(int hart) {
  const auto irq = plic.claim(hart);
  if (!irq)
  {
    return;
  }
  const bool routed = router.dispatch(irq);
  plic.complete(hart, irq);
  if (!routed)
  {
    xv::print::printk("unexpected interrupt irq=%d\n", irq);
  }
}

void deliver(void *context)
{
  auto &registration = *static_cast<Registration *>(context);
  xv::routes::drivers_deliver_irq.send(registration.cookie);
}

xv::interrupt_abi::Registration *register_irq(unsigned irq, void *cookie)
{
  auto *memory = xv::routes::memory_allocate_object.send(sizeof(Registration), alignof(Registration));
  if (!memory)
    return nullptr;
  auto *registration = new (memory) Registration(cookie);
  if (router.register_handler(irq, registration->handler, registration, deliver))
    return registration;
  xv::routes::memory_free_object.send(registration);
  return nullptr;
}

void unregister_irq(xv::interrupt_abi::Registration *registration)
{
  auto *record = static_cast<Registration *>(registration);
  router.unregister_handler(record->handler);
  xv::routes::memory_free_object.send(record);
}
}

void wire_routes()
{
  xv::routes::interrupts_initialize.bind(initialize);
  xv::routes::interrupts_initialize_hart.bind([](int hart) { router.initialize_hart(hart); });
  xv::routes::external_interrupt.bind(handle_external_interrupt);
  xv::routes::interrupts_register.bind(register_irq);
  xv::routes::interrupts_unregister.bind(unregister_irq);
}
}
