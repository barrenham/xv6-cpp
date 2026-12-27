export module xv.layer_bridge;

import xv.message_router;
import xv.lower_messages;

export namespace xv::bridge
{
template <class Signature>
class Downward;

// The upper router subscribes the bridge. The destination handler lives in
// the lower dispatcher. The publishing stack carries the synchronous reply.
template <class Result, class... Arguments>
class Downward<Result(Arguments...)>
{
public:
  using Handler = Result (*)(Arguments...);

  void bind(Handler handler)
  {
    lower_.subscribe(handler);
    upper_.subscribe(forward);
  }

  unsigned upper_subscribers() const { return upper_.subscribers(); }
  unsigned lower_subscribers() const { return lower_.subscribers(); }

  Result send(Arguments... arguments) const
  {
    return upper_.publish(*this, static_cast<Arguments &&>(arguments)...);
  }

  Result local(Arguments... arguments) const
  {
    return lower_.publish(static_cast<Arguments &&>(arguments)...);
  }

private:
  static Result forward(const Downward &bridge, Arguments... arguments)
  {
    return bridge.lower_.publish(static_cast<Arguments &&>(arguments)...);
  }

  xv::routes::Request<Result(const Downward &, Arguments...)> upper_;
  xv::lower_messages::Request<Result(Arguments...)> lower_;
};

template <class Signature>
class Upward;

// Lower publishers reach the upper subscriber through the bridge. A request
// originating in the upper layer stays on the upper router.
template <class Result, class... Arguments>
class Upward<Result(Arguments...)>
{
public:
  using Handler = Result (*)(Arguments...);

  void bind(Handler handler)
  {
    upper_.subscribe(handler);
    lower_.subscribe(forward);
  }

  unsigned upper_subscribers() const { return upper_.subscribers(); }
  unsigned lower_subscribers() const { return lower_.subscribers(); }

  Result send(Arguments... arguments) const
  {
    return upper_.publish(static_cast<Arguments &&>(arguments)...);
  }

  Result from_lower(Arguments... arguments) const
  {
    return lower_.publish(*this, static_cast<Arguments &&>(arguments)...);
  }

private:
  static Result forward(const Upward &bridge, Arguments... arguments)
  {
    return bridge.upper_.publish(static_cast<Arguments &&>(arguments)...);
  }

  xv::lower_messages::Request<Result(const Upward &, Arguments...)> lower_;
  xv::routes::Request<Result(Arguments...)> upper_;
};

void wire_services();
void initialize();
} // namespace xv::bridge
