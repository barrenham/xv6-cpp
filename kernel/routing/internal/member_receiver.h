#pragma once

namespace xv::routes
{
namespace detail
{
template <auto Method, auto Provider, class Pointer = decltype(Method)>
struct MemberReceiver;

template <auto Method, auto Provider, class Result, class Object, class... Arguments>
struct MemberReceiver<Method, Provider, Result (Object::*)(Arguments...)>
{
  static Result call(Object &object, Arguments... arguments)
  {
    return (object.*Method)(static_cast<Arguments &&>(arguments)...);
  }

  static Result call_service(Arguments... arguments)
  {
    if constexpr (requires { ((*Provider()).*Method)(static_cast<Arguments &&>(arguments)...); })
      return call(*Provider(), static_cast<Arguments &&>(arguments)...);
    else
      return call(Provider(), static_cast<Arguments &&>(arguments)...);
  }
};

template <auto Method, auto Provider, class Result, class Object, class... Arguments>
struct MemberReceiver<Method, Provider, Result (Object::*)(Arguments...) const>
{
  static Result call(const Object &object, Arguments... arguments)
  {
    return (object.*Method)(static_cast<Arguments &&>(arguments)...);
  }

  static Result call_service(Arguments... arguments)
  {
    if constexpr (requires { ((*Provider()).*Method)(static_cast<Arguments &&>(arguments)...); })
      return call(*Provider(), static_cast<Arguments &&>(arguments)...);
    else
      return call(Provider(), static_cast<Arguments &&>(arguments)...);
  }
};
}

template <auto Method, auto Provider = nullptr>
inline constexpr auto member_receiver = [] {
  if constexpr (Provider == nullptr)
    return &detail::MemberReceiver<Method, Provider>::call;
  else
    return &detail::MemberReceiver<Method, Provider>::call_service;
}();
}
