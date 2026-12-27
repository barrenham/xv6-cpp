export module xv.message_router;

export namespace xv::routes
{
template <class Signature>
class Request;

template <class Result, class... Arguments>
class Request<Result(Arguments...)>
{
public:
  using Handler = Result (*)(Arguments...);

  void subscribe(Handler handler)
  {
    Handler expected = nullptr;
    if (!handler || !__atomic_compare_exchange_n(&handler_, &expected, handler, false,
                                                 __ATOMIC_RELEASE, __ATOMIC_RELAXED))
      __builtin_trap();
  }

  Result publish(Arguments... arguments) const
  {
    auto handler = __atomic_load_n(&handler_, __ATOMIC_ACQUIRE);
    if (!handler)
      __builtin_trap();
    return handler(static_cast<Arguments &&>(arguments)...);
  }

  void bind(Handler handler) { subscribe(handler); }

  unsigned subscribers() const
  {
    return __atomic_load_n(&handler_, __ATOMIC_ACQUIRE) != nullptr;
  }

  Result send(Arguments... arguments) const
  {
    return publish(static_cast<Arguments &&>(arguments)...);
  }

private:
  Handler handler_ = nullptr;
};

template <class... Arguments>
class Notification
{
public:
  using Handler = void (*)(Arguments...);

  void subscribe(Handler handler)
  {
    if (!handler)
      __builtin_trap();
    for (auto &subscriber : subscribers_)
    {
      Handler expected = nullptr;
      if (__atomic_compare_exchange_n(&subscriber, &expected, handler, false,
                                      __ATOMIC_RELEASE, __ATOMIC_RELAXED))
        return;
      if (expected == handler)
        return;
    }
    __builtin_trap();
  }

  void publish(Arguments... arguments) const
  {
    for (const auto &subscriber : subscribers_)
      if (auto handler = __atomic_load_n(&subscriber, __ATOMIC_ACQUIRE))
        handler(arguments...);
  }

  unsigned subscribers() const
  {
    unsigned count = 0;
    for (const auto &subscriber : subscribers_)
      count += __atomic_load_n(&subscriber, __ATOMIC_ACQUIRE) != nullptr;
    return count;
  }

private:
  Handler subscribers_[4]{};
};

} // namespace xv::routes
