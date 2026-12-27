export module xv.interrupts:controller;

export namespace xv::interrupts
{
class InterruptController
{
public:
  virtual const char *name() const = 0;
  virtual void initialize() = 0;

  virtual void set_priority(unsigned irq, unsigned priority) = 0;
  virtual void initialize_hart(int hart) = 0;
  virtual void enable(int hart, unsigned irq) = 0;
  virtual unsigned claim(int hart) = 0;
  virtual void complete(int hart, unsigned irq) = 0;

protected:

  constexpr InterruptController() = default;
  ~InterruptController() = default;
};
} // namespace xv::interrupts
