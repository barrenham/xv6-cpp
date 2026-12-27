export module xv.drivers:router;

export import :interrupt;
import xv.sync;

export namespace xv::drivers
{
// The platform supplies the interrupt lines. Device bindings own the handlers.
class InterruptRouter final
{
public:

  struct Source;

  class Handler
  {
  public:
    constexpr Handler() = default;
    Handler(const Handler &) = delete;
    Handler &operator=(const Handler &) = delete;

  private:
    friend class InterruptRouter;
    Source *source_ = nullptr;
    Handler *next_ = nullptr;
    void *context_ = nullptr;
    void (*callback_)(void *) = nullptr;
  };

  struct Source
  {
    unsigned irq = 0;

  private:
    friend class InterruptRouter;
    xv::sync::SpinLock lock_;
    Handler *handlers_ = nullptr;
  };

  constexpr explicit InterruptRouter(InterruptController &controller)
      : controller_(controller)
  {
  }

  InterruptRouter(const InterruptRouter &) = delete;
  InterruptRouter &operator=(const InterruptRouter &) = delete;

  void configure(Source *sources, unsigned count);
  void initialize();
  void initialize_hart(int hart);
  // The owner serializes changes to its handler and unregisters before release.
  // Callbacks run with interrupts disabled and must not change this IRQ's handlers.
  bool register_handler(unsigned irq, Handler &, void *context, void (*callback)(void *));
  void unregister_handler(Handler &);
  bool dispatch(unsigned irq);

private:

  Source *find_source(unsigned irq) const;

  InterruptController &controller_;
  Source *sources_ = nullptr;
  unsigned count_ = 0;
};
} // namespace xv::drivers
