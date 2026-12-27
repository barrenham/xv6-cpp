#pragma once

namespace xv::routes
{
// The owner binds the receiver and its lifetime before publishing the port.
template <class... Arguments>
class BoundRequest
{
public:
  using Handler = void (*)(void *, Arguments...);

  constexpr BoundRequest(void *receiver, Handler handler)
      : receiver_(receiver), handler_(handler) {}

  void send(Arguments... arguments) const
  {
    handler_(receiver_, static_cast<Arguments &&>(arguments)...);
  }

private:
  void *receiver_;
  Handler handler_;
};
} // namespace xv::routes
