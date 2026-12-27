module;
#include "kernel/io/kmodule_v2.h"
#include "kernel/io/characters.h"
#include "kernel/io/kmodule_v3.h"
#include "kernel/core/arch/riscv/register_constants.h"
#include "kernel/core/memory/layout/memlayout.h"
#include "kernel/core/support/placement_new.hpp"
module xv.drivers;
import xv.memory_routes;
import xv.routes;
import xv.kernel_services;
import :module_runtime;
import :serial_proxy;
import :platform;
import xv.device_routes;
import xv.runtime;
import xv.print;

namespace xv::drivers::modules
{
bool
callback(const Image &image, unsigned long address) {
  if (address < image.base || address - image.base >= image.bytes || address & 1)
  {
    return false;
  }
  return xv::routes::memory_executable_address.send(address);
}

constinit SerialProxy serial;

namespace
{
class CharacterProxy final : public CharacterDevice
{
public:

  constexpr CharacterProxy() = default;

  void
  configure(xv::characters::Handle name, const xv_kmod_character &operations, bool session) {
    name_ = name;
    operations_ = operations;
    session_ = session;
  }

  const char *
  name() const override {
    return xv::routes::characters_view.send(name_, 0).data;
  }

  void
  initialize() override {
  }

  CharacterDevice *
  open(bool nonblocking) override {
    xv_kmod_synchronize();
    void *context = operations_.open(operations_.context, nonblocking);
    if (!context)
    {
      return nullptr;
    }
    auto *page = xv::routes::memory_allocate_page.send(0);
    if (!page)
    {
      operations_.close(context);
      return nullptr;
    }
    auto *session = new (page) CharacterProxy;
    auto operations = operations_;
    operations.context = context;
    auto name = xv::routes::characters_retain.send(name_);
    if (!name)
    {
      operations.close(context);
      session->~CharacterProxy();
      xv::routes::memory_free_page.send(session, 0);
      return nullptr;
    }
    session->configure(name, operations, true);
    return session;
  }

  int
  read(IoBuffer destination, int count) override {
    xv_kmod_synchronize();
    return operations_.read(operations_.context,
                            {destination.address,
                             destination.space == AddressSpace::User,
                             destination.nonblocking},
                            count);
  }

  int
  write(IoBuffer source, int count) override {
    xv_kmod_synchronize();
    return operations_.write(
        operations_.context,
        {source.address, source.space == AddressSpace::User, source.nonblocking},
        count);
  }

  void
  put_sync(int) override {
  }

  int
  ioctl(unsigned request, IoBuffer argument) override {
    xv_kmod_synchronize();
    return operations_.ioctl(
        operations_.context, request,
        {argument.address, argument.space == AddressSpace::User, argument.nonblocking});
  }

  unsigned
  poll(xv::sync::PollTable *table) override {
    xv_kmod_synchronize();
    return operations_.poll(operations_.context, table);
  }

  void
  close() override {
    xv_kmod_synchronize();
    operations_.close(operations_.context);
    if (session_)
    {
      xv::routes::characters_release.send(name_);
      this->~CharacterProxy();
      xv::routes::memory_free_page.send(this, 0);
    }
  }

private:

  xv_kmod_character operations_{};
  xv::characters::Handle name_ = nullptr;
  bool session_ = false;
};

constinit CharacterProxy characters[32];
unsigned character_count = 0;

class NetworkProxy final : public EthernetDevice
{
public:

  constexpr NetworkProxy() = default;

  Binding *binding = nullptr;
  EthernetReceiver *receiver = nullptr;
  mutable xv::sync::SpinLock gate;
  bool suspended = false;

  bool
  online() const override {
    xv::sync::ScopedLock guard(gate);
    xv_kmod_synchronize();
    return binding && !suspended &&
           __atomic_load_n(&modules::online[binding->index], __ATOMIC_ACQUIRE) &&
           binding->ethernet.online(binding->ethernet.context);
  }

  bool
  carrier() const override {
    xv::sync::ScopedLock guard(gate);
    xv_kmod_synchronize();
    return binding && !suspended &&
           __atomic_load_n(&modules::online[binding->index], __ATOMIC_ACQUIRE) &&
           binding->ethernet.carrier(binding->ethernet.context);
  }

  void
  mac_address(unsigned char *out) const override {
    xv::sync::ScopedLock guard(gate);
    xv_kmod_synchronize();
    if (binding && !suspended)
    {
      binding->ethernet.mac(binding->ethernet.context, out);
    }
    else
    {
      xv::runtime::fill(out, 0, 6);
    }
  }

  bool
  transmit(void *page, unsigned count) override {
    xv::sync::ScopedLock guard(gate);
    if (!binding || suspended ||
        !__atomic_load_n(&modules::online[binding->index], __ATOMIC_ACQUIRE) ||
        !binding->image->pool.adopt(page))
    {
      return false;
    }
    xv_kmod_synchronize();
    bool accepted = binding->ethernet.transmit(binding->ethernet.context, page, count);
    if (!accepted)
    {
      binding->image->pool.detach(page);
    }
    else
    {
      __atomic_fetch_add(&binding->image->transfers, 1UL, __ATOMIC_RELAXED);
    }
    return accepted;
  }

  bool
  promiscuous(bool enabled) override {
    xv::sync::ScopedLock guard(gate);
    xv_kmod_synchronize();
    return binding && !suspended &&
           __atomic_load_n(&modules::online[binding->index], __ATOMIC_ACQUIRE) &&
           binding->ethernet.promiscuous(binding->ethernet.context, enabled);
  }
};

constinit NetworkProxy networks[4];
unsigned network_size = 0;

void *
page(void *owner) {
  return static_cast<Image *>(owner)->pool.allocate();
}

void
free_page(void *owner, void *address, bool shared) {
  static_cast<Image *>(owner)->pool.release(address, shared);
}

void *
cpu() {
  return xv::routes::process_current_cpu_identity.send();
}

int
pid() {
  return xv::routes::process_has_current_task.send() ? xv::routes::process_task_thread_id.send() : 0;
}

void
poll_watch(void *table, void *channel) {
  if (table)
  {
    static_cast<xv::sync::PollTable *>(table)->watch(channel);
  }
}

unsigned
poll_events(void *table) {
  return table ? static_cast<xv::sync::PollTable *>(table)->events() : 0;
}

int
character(void *token, const char *name, unsigned major, unsigned minor, unsigned mode,
          const xv_kmod_character *operations) {
  auto &binding = *static_cast<Binding *>(token);
  const auto &image = *binding.image;
  if (character_count == 32 || !operations ||
      !callback(image, reinterpret_cast<unsigned long>(operations->open)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->close)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->read)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->write)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->ioctl)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->poll)))
  {
    return -1;
  }
  xv::characters::Handle label;
  if (xv::routes::characters_copy_bytes.send(name, 14, label) != xv::characters::Status::Ok)
    return -1;
  auto &proxy = characters[character_count];
  proxy.configure(label, *operations, false);
  if (!xv::routes::publish_dynamic_character.send(name, major, minor, mode, proxy))
  {
    proxy.configure(nullptr, {}, false);
    xv::routes::characters_release.send(label);
    return -1;
  }
  binding.publications |= 1;
  ++character_count;
  return 0;
}

int
set_serial(void *token, const xv_kmod_serial *operations) {
  auto &binding = *static_cast<Binding *>(token);
  const auto &image = *binding.image;
  if (!operations ||
      !callback(image, reinterpret_cast<unsigned long>(operations->transmit)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->put)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->drain)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->writable)))
  {
    return -1;
  }
  binding.serial = *operations;
  binding.publications |= 2;
  serial.publish(binding);
  return 0;
}

int
set_network(void *token, const xv_kmod_ethernet *operations) {
  auto &binding = *static_cast<Binding *>(token);
  const auto &image = *binding.image;
  unsigned selected = 0;
  while (selected < network_size && networks[selected].binding)
  {
    ++selected;
  }
  if (selected == 4 ||
      __atomic_load_n(&binding.network_slot, __ATOMIC_ACQUIRE) != ~0U || !operations ||
      !callback(image, reinterpret_cast<unsigned long>(operations->online)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->carrier)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->mac)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->transmit)) ||
      !callback(image, reinterpret_cast<unsigned long>(operations->promiscuous)))
  {
    return -1;
  }
  binding.ethernet = *operations;
  binding.publications |= 4;
  {
    xv::sync::ScopedLock guard(networks[selected].gate);
    networks[selected].binding = &binding;
    networks[selected].suspended = false;
    __atomic_store_n(&networks[selected].receiver,
                     static_cast<EthernetReceiver *>(nullptr), __ATOMIC_RELEASE);
  }
  __atomic_store_n(&binding.network_slot, selected, __ATOMIC_RELEASE);
  if (selected == network_size)
  {
    __atomic_store_n(&network_size, selected + 1, __ATOMIC_RELEASE);
  }
  return 0;
}

int
set_interrupt(void *token, void *context, void (*handler)(void *)) {
  auto &binding = *static_cast<Binding *>(token);
  if (handler && !callback(*binding.image, reinterpret_cast<unsigned long>(handler)))
  {
    return -1;
  }
  return set_binding_interrupt(binding, context, handler) ? 0 : -1;
}

void
serial_input(void *, int character) {
  serial.receive(character);
}

void
ethernet_input(void *token, void *page, unsigned count) {
  auto &binding = *static_cast<Binding *>(token);
  binding.image->pool.detach(page);
  auto slot = __atomic_load_n(&binding.network_slot, __ATOMIC_ACQUIRE);
  auto *receiver = slot < __atomic_load_n(&network_size, __ATOMIC_ACQUIRE)
                       ? __atomic_load_n(&networks[slot].receiver, __ATOMIC_ACQUIRE)
                       : nullptr;
  if (receiver)
  {
    xv::routes::ethernet_receive.send(*receiver, page, count);
  }
  else
  {
    xv::routes::memory_free_page.send(page, 0);
  }
}
} // namespace

int
attach(Image &image, const xv_kmod_device_v3 &device) {
  if (!image.services.abi)
  {
    image.pool.initialize();
    image.services = {sizeof(xv_kmod_host_v2),
                      XV_KMOD_ABI_V2,
                      &image,
                      page,
                      free_page,
                      xv::sync::push_interrupts_off,
                      xv::sync::pop_interrupts_off,
                      cpu,
                      pid,
                      detail::prepare_sleep,
                      detail::prepare_interruptible_sleep,
                      detail::sleep_process,
                      detail::wake_processes,
                      +[](void *channel) { xv::routes::process_wakeup_one.send(channel); },
                      detail::process_killed,
                      xv::print::panic,
                      detail::panicking,
                      detail::panicked,
                      detail::effective_uid,
                      detail::effective_gid,
                      detail::terminal_milliseconds,
                      detail::copy_in,
                      detail::copy_out,
                      detail::wait_device_completion,
                      poll_watch,
                      poll_events,
                      detail::map_dma_pages,
                      detail::mapped_dma_pages,
                      detail::unmap_dma_pages,
                      character,
                      set_serial,
                      set_network,
                      set_interrupt,
                      serial_input,
                      ethernet_input};
  }
  xv_kmod_synchronize();
  int result = image.driver->abi >= XV_KMOD_ABI_V3
                   ? reinterpret_cast<const xv_kmod_driver_v3 *>(image.driver)
                         ->attach(&image.services, &device)
                   : reinterpret_cast<const xv_kmod_driver_v2 *>(image.driver)
                         ->attach(&image.services, &device.base);
  if (result < 0)
  {
    set_interrupt(device.base.binding, nullptr, nullptr);
    return -1;
  }
  ++image.bound;
  auto &binding = *static_cast<Binding *>(device.base.binding);
  __atomic_store_n(&online[binding.index], 1U, __ATOMIC_RELEASE);
  return 0;
}

void
quiesce_network(Binding &binding) {
  unsigned slot = __atomic_load_n(&binding.network_slot, __ATOMIC_ACQUIRE);
  if (slot >= 4)
  {
    return;
  }
  xv::sync::ScopedLock guard(networks[slot].gate);
  networks[slot].suspended = true;
  __atomic_store_n(&networks[slot].receiver, static_cast<EthernetReceiver *>(nullptr),
                   __ATOMIC_RELEASE);
}

void
detach_network(Binding &binding) {
  unsigned slot = __atomic_load_n(&binding.network_slot, __ATOMIC_ACQUIRE);
  if (slot >= 4)
  {
    return;
  }
  xv::sync::ScopedLock guard(networks[slot].gate);
  networks[slot].binding = nullptr;
  binding.ethernet = {};
  __atomic_store_n(&binding.network_slot, ~0U, __ATOMIC_RELEASE);
}

unsigned
network_count() {
  return __atomic_load_n(&network_size, __ATOMIC_ACQUIRE);
}

EthernetDevice &
network_proxy(unsigned index) {
  if (index >= 4)
  {
    xv::print::panic("driver: invalid network index");
  }
  return networks[index];
}

void
network_receiver(unsigned index, EthernetReceiver &receiver) {
  if (index >= network_count())
  {
    return;
  }
  __atomic_store_n(&networks[index].receiver, &receiver, __ATOMIC_RELEASE);
}
} // namespace xv::drivers::modules
