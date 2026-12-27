module xv.interrupts;

import :plic;


namespace xv::interrupts
{
volatile unsigned &Plic::register_at(unsigned offset) const
{
  return *reinterpret_cast<volatile unsigned *>(base_ + offset);
}

unsigned Plic::context(int hart) const
{
  if (hart < 0 || unsigned(hart) >= context_count_ || !contexts_ || contexts_[hart] == ~0U)
    fail("PLIC: no supervisor context for hart");
  return contexts_[hart];
}

void Plic::initialize()
{
  // Source priorities are supplied by InterruptRouter.
}

void Plic::set_priority(unsigned irq, unsigned priority)
{
  register_at(irq * 4) = priority;
}

void Plic::initialize_hart(int hart)
{
  for (unsigned word = 0; word < 32; ++word)
  {
    register_at(0x2000 + context(hart) * 0x80 + word * 4) = 0;
  }
  register_at(0x200000 + context(hart) * 0x1000) = 0;
}

void Plic::enable(int hart, unsigned irq)
{
  unsigned offset = 0x2000 + context(hart) * 0x80 + (irq / 32) * 4;
  unsigned mask = register_at(offset);
  register_at(offset) = mask | (1U << (irq % 32));
}

unsigned Plic::claim(int hart)
{
  return register_at(0x200004 + context(hart) * 0x1000);
}

void Plic::complete(int hart, unsigned irq)
{
  register_at(0x200004 + context(hart) * 0x1000) = irq;
}
} // namespace xv::interrupts
