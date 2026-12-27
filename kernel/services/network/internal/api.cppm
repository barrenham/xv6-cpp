export module xv.net:internal_routes;

export namespace xv::net::internal
{
// A synchronous route for one stack instance. The receiver is owned by the
// stack and outlives the ports connected to it. Arguments are borrowed for
// the duration of the request, including packet pages.
template <class Signature>
class Request;

template <class Result, class... Arguments>
class Request<Result(Arguments...)>
{
public:
  constexpr Request() = default;

  template <auto Method, class Receiver>
  static constexpr Request to(Receiver &receiver)
  {
    return Request(&receiver, [](void *context, Arguments... arguments) -> Result {
      return (static_cast<Receiver *>(context)->*Method)(static_cast<Arguments &&>(arguments)...);
    });
  }

  explicit operator bool() const { return handler_ != nullptr; }

  Result send(Arguments... arguments) const
  {
    if (!handler_)
      __builtin_trap();
    return handler_(receiver_, static_cast<Arguments &&>(arguments)...);
  }

private:
  using Handler = Result (*)(void *, Arguments...);

  constexpr Request(void *receiver, Handler handler)
      : receiver_(receiver), handler_(handler) {}

  void *receiver_ = nullptr;
  Handler handler_ = nullptr;
};
}
