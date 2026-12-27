module;
#ifdef XV_INTERRUPT_CONTRACT_TEST
#include <cstdlib>
#endif

module xv.interrupts;

import :router;


import xv.sync;

namespace xv::interrupts
{
#ifdef XV_INTERRUPT_CONTRACT_TEST
[[noreturn]] void fail(const char *) { std::_Exit(99); }
#endif
void
InterruptRouter::configure(Source *sources, unsigned count) {
  sources_ = sources;
  count_ = count;
}

InterruptRouter::Source *
InterruptRouter::find_source(unsigned irq) const {
  for (unsigned i = 0; i < count_; ++i)
  {
    if (sources_[i].irq == irq)
    {
      return &sources_[i];
    }
  }
  return nullptr;
}

void
InterruptRouter::initialize() {
  if (count_ && !sources_)
  {
    fail("interrupt router: missing sources");
  }
  for (unsigned i = 0; i < count_; ++i)
  {
    auto &source = sources_[i];
    if (!source.irq)
    {
      fail("interrupt router: invalid source");
    }
    if (find_source(source.irq) != &source)
    {
      fail("interrupt router: duplicate IRQ");
    }
    source.lock_.init("IRQ handlers");
  }

  controller_.initialize();
  for (unsigned i = 0; i < count_; ++i)
  {
    controller_.set_priority(sources_[i].irq, 1);
  }
}

void
InterruptRouter::initialize_hart(int hart) {
  controller_.initialize_hart(hart);
  for (unsigned i = 0; i < count_; ++i)
  {
    controller_.enable(hart, sources_[i].irq);
  }
}

bool
InterruptRouter::register_handler(unsigned irq, Handler &handler, void *context,
                                  void (*callback)(void *)) {
  auto *source = find_source(irq);
  if (!source || !callback || (handler.source_ && handler.source_ != source))
  {
    return false;
  }

  xv::sync::ScopedLock guard(source->lock_);
  if (!handler.source_)
  {
    handler.next_ = source->handlers_;
    source->handlers_ = &handler;
    handler.source_ = source;
  }
  handler.context_ = context;
  handler.callback_ = callback;
  return true;
}

void
InterruptRouter::unregister_handler(Handler &handler) {
  auto *source = handler.source_;
  if (!source)
  {
    return;
  }

  xv::sync::ScopedLock guard(source->lock_);
  auto **link = &source->handlers_;
  while (*link != &handler)
  {
    link = &(*link)->next_;
  }
  *link = handler.next_;
  handler.source_ = nullptr;
  handler.next_ = nullptr;
  handler.context_ = nullptr;
  handler.callback_ = nullptr;
}

bool
InterruptRouter::dispatch(unsigned irq) {
  auto *source = find_source(irq);
  if (!source)
  {
    return false;
  }

  // INTx may be shared. Each handler acknowledges only its own device.
  xv::sync::ScopedLock guard(source->lock_);
  for (auto *handler = source->handlers_; handler; handler = handler->next_)
  {
    handler->callback_(handler->context_);
  }
  return true;
}
} // namespace xv::interrupts
