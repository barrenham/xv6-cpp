module;
#include "kernel/core/support/flow.h"

module xv.drivers;
import :e1000;
import :platform;

namespace xv::drivers
{

namespace flow = xv::flow;

namespace
{
constexpr unsigned InterruptCause = 0x00c0;
constexpr unsigned InterruptMaskSet = 0x00d0;
constexpr unsigned InterruptMaskClear = 0x00d8;
constexpr unsigned TransmitTail = 0x3818;
constexpr unsigned ReceiveTail = 0x2818;
constexpr unsigned TxDone = 1U << 0;
constexpr unsigned RxOverrun = 1U << 6;
constexpr unsigned RxTimer = 1U << 7;
constexpr unsigned DescriptorDone = 1U << 0;
constexpr unsigned EndOfPacket = 1U << 1;
constexpr unsigned MaxFrame = 1514;
constexpr unsigned EthernetHeader = 14;
}

struct E1000::InitializeFlow
{
  struct Context
  {
    E1000 &owner;
    unsigned index = 0;
    bool ok = false;
  };

  static void
  lock(Context &c) noexcept {
    c.owner.lock_.init("e1000");
  }

  static bool
  configured(Context &c) noexcept {
    return c.owner.receiver_ && c.owner.resources_ready_;
  }

  static void
  reset(Context &c) noexcept {
    c.owner.registers_.write32(InterruptMaskClear, ~0U);
    c.owner.registers_.write32(0, c.owner.registers_.read32(0) | (1U << 26));
    unsigned tries = 100000;
    while ((c.owner.registers_.read32(0) & (1U << 26)) && --tries)
    {
    }
    c.ok = tries != 0;
  }

  static bool
  ok(Context &c) noexcept {
    return c.ok;
  }

  static void
  mac(Context &c) noexcept {
    c.owner.registers_.write32(InterruptMaskClear, ~0U);
    c.owner.registers_.read32(InterruptCause);
    for (unsigned word = 0; word < 3; ++word)
    {
      c.owner.registers_.write32(0x14, 1 | (word << 8));
      unsigned budget = 100000;
      while (!(c.owner.registers_.read32(0x14) & 0x10) && --budget)
      {
      }
      if (!budget)
      {
        c.ok = false;
        return;
      }
      unsigned value = c.owner.registers_.read32(0x14) >> 16;
      c.owner.mac_[word * 2] = value;
      c.owner.mac_[word * 2 + 1] = value >> 8;
    }
    c.ok = !(c.owner.mac_[0] & 1);
  }

  static void
  allocate(Context &c) noexcept {
    for (; c.index < Count; ++c.index)
    {
      c.owner.received_[c.index] = detail::allocate_dma_page();
      if (!c.owner.received_[c.index])
      {
        c.ok = false;
        return;
      }
      c.owner.rx_[c.index].address =
          reinterpret_cast<unsigned long>(c.owner.received_[c.index]);
      c.owner.tx_[c.index].status = 1;
    }
    c.ok = true;
  }

  static void
  rollback(Context &c) noexcept {
    while (c.index)
    {
      detail::free_dma_page(c.owner.received_[--c.index]);
    }
  }

  static void
  program(Context &c) noexcept {
    auto tx = reinterpret_cast<unsigned long>(c.owner.tx_);
    auto rx = reinterpret_cast<unsigned long>(c.owner.rx_);
    c.owner.registers_.write32(0x3800, tx);
    c.owner.registers_.write32(0x3804, tx >> 32);
    c.owner.registers_.write32(0x3808, sizeof(c.owner.tx_));
    c.owner.registers_.write32(0x3810, 0);
    c.owner.registers_.write32(TransmitTail, 0);
    c.owner.registers_.write32(0x2800, rx);
    c.owner.registers_.write32(0x2804, rx >> 32);
    c.owner.registers_.write32(0x2808, sizeof(c.owner.rx_));
    c.owner.registers_.write32(0x2810, 0);
    c.owner.registers_.write32(ReceiveTail, Count - 1);
    c.owner.registers_.write32(0x5400, unsigned(c.owner.mac_[0]) |
                                           (unsigned(c.owner.mac_[1]) << 8) |
                                           (unsigned(c.owner.mac_[2]) << 16) |
                                           (unsigned(c.owner.mac_[3]) << 24));
    c.owner.registers_.write32(0x5404, 0x80000000U | c.owner.mac_[4] |
                                           (unsigned(c.owner.mac_[5]) << 8));
    for (unsigned i = 0; i < 128; ++i)
    {
      c.owner.registers_.write32(0x5200 + i * 4, 0);
    }
    c.owner.registers_.write32(0x410, 10 | (8 << 10) | (6 << 20));
    c.owner.registers_.write32(0x400, 2 | 8 | (0x10 << 4) | (0x40 << 12));
    c.owner.registers_.write32(0x2820, 0);
    c.owner.registers_.write32(0x282c, 0);
  }

  static void
  start(Context &c) noexcept {
    detail::io_barrier();
    c.owner.ready_ = true;
    c.owner.registers_.write32(0x100, 2 | (1 << 15) | (1 << 26));
    c.owner.registers_.write32(InterruptMaskSet, RxTimer | RxOverrun);
  }
  struct Lock;
  struct Reset;
  struct Mac;
  struct Allocate;
  struct Rollback;
  struct Program;
  struct Start;
  using Graph = flow::graph<
      Lock,
      flow::types<
          flow::node<
              Lock, flow::action<&lock>,
              flow::branch<flow::condition<&configured>, flow::go<Reset>, flow::stop>>,
          flow::node<Reset, flow::action<&reset>,
                     flow::branch<flow::condition<&ok>, flow::go<Mac>, flow::stop>>,
          flow::node<
              Mac, flow::action<&mac>,
              flow::branch<flow::condition<&ok>, flow::go<Allocate>, flow::stop>>,
          flow::node<Allocate, flow::action<&allocate>,
                     flow::branch<flow::condition<&ok>, flow::go<Program>,
                                  flow::go<Rollback>>>,
          flow::node<Rollback, flow::action<&rollback>, flow::stop>,
          flow::node<Program, flow::action<&program>, flow::go<Start>>,
          flow::node<Start, flow::action<&start>, flow::stop>>>;
};

void
E1000::initialize() {
  InitializeFlow::Context context{*this};
  (void)InitializeFlow::Graph::run<0>(context);
}

void
E1000::reclaim_tx() {
  // Descriptors complete in ring order. Stop at the first device-owned entry.
  while (tx_pending_ &&
         (__atomic_load_n(&tx_[tx_head_].status, __ATOMIC_ACQUIRE) & DescriptorDone))
  {
    detail::free_dma_page(transmitted_[tx_head_]);
    transmitted_[tx_head_] = nullptr;
    tx_head_ = (tx_head_ + 1) % Count;
    --tx_pending_;
  }
  if (tx_irq_enabled_ && tx_pending_ < Count / 2)
  {
    registers_.write32(InterruptMaskClear, TxDone);
    tx_irq_enabled_ = false;
  }
}

bool
E1000::transmit(void *page, unsigned length) {
  if (!page || length < EthernetHeader || length > MaxFrame)
    return false;

  xv::sync::ScopedLock guard(lock_);
  if (!ready_)
    return false;
  reclaim_tx();
  if (tx_pending_ == Count - 1)
    return false;

  auto &descriptor = tx_[tx_tail_];
  descriptor.address = reinterpret_cast<unsigned long>(page);
  descriptor.length = length;
  descriptor.command = 1 | 2 | 8; // EOP, insert FCS, report descriptor status.
  descriptor.status = 0;
  transmitted_[tx_tail_] = page;
  tx_tail_ = (tx_tail_ + 1) % Count;
  ++tx_pending_;

  // Leave completion interrupts masked for small bursts. The next TX or RX
  // reclaims them. Request an interrupt when TX alone builds up a backlog.
  if (!tx_irq_enabled_ && tx_pending_ >= Count / 2)
  {
    registers_.write32(InterruptMaskSet, TxDone);
    tx_irq_enabled_ = true;
  }
  detail::io_barrier();
  registers_.write32(TransmitTail, tx_tail_);
  return true;
}

void
E1000::handle_interrupt() {
  struct Frame
  {
    void *page;
    unsigned length;
  };
  Frame frames[Count];
  unsigned count = 0;
  EthernetReceiver *receiver;
  {
    xv::sync::ScopedLock guard(lock_);
    if (!ready_)
      return;
    registers_.read32(InterruptCause);
    reclaim_tx();
    receiver = receiver_;

    unsigned drained = 0, tail = rx_next_;
    while (drained < Count)
    {
      auto &descriptor = rx_[rx_next_];
      auto status = __atomic_load_n(&descriptor.status, __ATOMIC_ACQUIRE);
      if (!(status & DescriptorDone))
        break;

      detail::io_barrier();
      unsigned length = descriptor.length;
      const bool last = status & EndOfPacket;
      if (last && !discarding_rx_ && !descriptor.errors &&
          length >= EthernetHeader && length <= MaxFrame)
      {
        if (auto *replacement = detail::allocate_dma_page())
        {
          frames[count++] = {received_[rx_next_], length};
          received_[rx_next_] = replacement;
          descriptor.address = reinterpret_cast<unsigned long>(replacement);
        }
      }
      discarding_rx_ = !last;
      descriptor.status = 0;
      descriptor.errors = 0;
      tail = rx_next_;
      rx_next_ = (rx_next_ + 1) % Count;
      ++drained;
    }
    if (drained)
    {
      detail::io_barrier();
      registers_.write32(ReceiveTail, tail);
    }
  }

  for (unsigned i = 0; i < count; ++i)
    receiver->receive_frame(frames[i].page, frames[i].length);
}
} // namespace xv::drivers

namespace xv::drivers
{
bool
E1000::promiscuous(bool enable) {
  xv::sync::ScopedLock guard(lock_);
  if (!ready_)
  {
    return false;
  }
  unsigned control = registers_.read32(0x100);
  registers_.write32(0x100, enable ? control | 0x18U : control & ~0x18U);
  detail::io_barrier();
  return true;
}
} // namespace xv::drivers

namespace xv::drivers
{
bool
E1000::shutdown(bool surprise) {
  xv::sync::ScopedLock guard(lock_);
  ready_ = false;
  if (!surprise)
  {
    registers_.write32(InterruptMaskClear, ~0U);
    registers_.write32(0x100, 0);
    registers_.write32(0x400, 0);
    registers_.write32(0, registers_.read32(0) | (1U << 26));
    unsigned budget = 100000;
    while ((registers_.read32(0) & (1U << 26)) && --budget)
    {
    }
    if (!budget)
    {
      return false;
    }
    registers_.read32(InterruptCause);
  }
  detail::io_barrier();
  for (unsigned i = 0; i < Count; ++i)
  {
    if (transmitted_[i])
    {
      detail::free_dma_page(transmitted_[i]);
      transmitted_[i] = nullptr;
    }
    if (received_[i])
    {
      detail::free_dma_page(received_[i]);
      received_[i] = nullptr;
    }
  }
  receiver_ = nullptr;
  return true;
}
} // namespace xv::drivers
