export module xv.message_router;

export namespace xv::routes
{
struct KernelRoutePath
{
  static constexpr unsigned Capacity = 96;
  char text[Capacity]{};

  consteval explicit KernelRoutePath(const char *mount)
  {
    if (mount[0] != '/')
      __builtin_trap();
    unsigned length = 0;
    for (; mount[length]; ++length)
    {
      if (length + 1 == Capacity ||
          (length && mount[length] == '/' && (!mount[length + 1] || mount[length - 1] == '/')))
        __builtin_trap();
      text[length] = mount[length];
    }
  }

  consteval KernelRoutePath operator/(const char *segment) const
  {
    auto result = *this;
    unsigned length = 1;
    while (result.text[length])
      ++length;
    if (length != 1)
    {
      if (length + 1 == Capacity)
        __builtin_trap();
      result.text[length++] = '/';
    }
    if (!segment[0])
      __builtin_trap();
    for (unsigned i = 0; segment[i]; ++i)
    {
      if (segment[i] == '/' || length + 1 == Capacity)
        __builtin_trap();
      result.text[length++] = segment[i];
    }
    return result;
  }
};

consteval KernelRoutePath service_path(const char *mount, const char *owner, const char *name)
{
  unsigned prefix = 0;
  while (owner[prefix] && owner[prefix] == name[prefix])
    ++prefix;
  return KernelRoutePath{mount} / (!owner[prefix] && name[prefix] == '_' ? name + prefix + 1 : name);
}

using RouteError = void (*)(const char *path, const char *message);
inline constinit RouteError route_error = nullptr;

[[noreturn]] inline void fail_route(const char *path, const char *message)
{
  if (route_error && path)
    route_error(path, message);
  __builtin_trap();
}

// Each complete path has a typed work entry. Its C++ alias selects the entry at
// compile time, so synchronous dispatch needs no string search or allocation.
template <KernelRoutePath Path, class Transport>
struct MountedRoute final : Transport
{
  static constexpr KernelRoutePath address = Path;
  constexpr MountedRoute() : Transport(address.text) {}
};

template <KernelRoutePath Path, class Transport>
inline constinit MountedRoute<Path, Transport> route_at;

template <class Signature>
class Request;

template <class Result, class... Arguments>
class Request<Result(Arguments...)>
{
public:
  using Handler = Result (*)(Arguments...);
  constexpr explicit Request(const char *path = nullptr) : path_(path) {}

  void subscribe(Handler handler)
  {
    Handler expected = nullptr;
    if (!handler || !__atomic_compare_exchange_n(&handler_, &expected, handler, false,
                                                 __ATOMIC_RELEASE, __ATOMIC_RELAXED))
      fail_route(path_, "invalid or duplicate receiver");
  }

  Result publish(Arguments... arguments) const
  {
    auto handler = __atomic_load_n(&handler_, __ATOMIC_ACQUIRE);
    if (!handler)
      fail_route(path_, "no receiver registered");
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
  const char *path_;
  Handler handler_ = nullptr;
};

template <class... Arguments>
class Notification
{
public:
  using Handler = void (*)(Arguments...);
  constexpr explicit Notification(const char *path = nullptr) : path_(path) {}

  void subscribe(Handler handler)
  {
    if (!handler)
      fail_route(path_, "invalid subscriber");
    for (auto &subscriber : subscribers_)
    {
      Handler expected = nullptr;
      if (__atomic_compare_exchange_n(&subscriber, &expected, handler, false,
                                      __ATOMIC_RELEASE, __ATOMIC_RELAXED))
        return;
      if (expected == handler)
        return;
    }
    fail_route(path_, "subscriber table full");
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
  const char *path_;
  Handler subscribers_[4]{};
};

} // namespace xv::routes
