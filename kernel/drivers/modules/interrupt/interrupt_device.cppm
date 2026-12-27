export module xv.drivers:interrupt;

export import :device;

export namespace xv::drivers
{
class InterruptDevice : public Device
{
public:

  virtual unsigned irq() const = 0;
  virtual void handle_interrupt() = 0;

protected:

  constexpr InterruptDevice() = default;
  ~InterruptDevice() = default;
};

} // namespace xv::drivers
