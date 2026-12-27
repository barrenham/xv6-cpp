export module xv.lower_messages;

import xv.message_router;

export namespace xv::lower_messages
{
// A lower request has one handler and returns on the publishing stack.
template <class Signature>
using Request = xv::routes::Request<Signature>;

template <class... Arguments>
using Notification = xv::routes::Notification<Arguments...>;

inline constinit Request<void()> system_call;
inline constinit Request<void(int)> external_interrupt;
inline constinit Request<void()> terminal_timer;
inline constinit Request<long(unsigned, unsigned long, unsigned long)> driver_control;
inline constinit Notification<unsigned, bool> network_device_changed;
}
