module;
#include <concepts>
#include <functional>
export module Engine.Foundation.EventSystem;
import Engine.Foundation.Event;
import Engine.Foundation.EventHandler;
import Engine.Foundation.EventStorage;



export eventSystem::EventStorage& getEventStorage() noexcept
{
  return eventSystem::g_eventStorage;
}

export template <typename... TCallbackArgs>
eventSystem::CEventHandler<TCallbackArgs...> createEventHandler(
    eventSystem::CEvent<TCallbackArgs...>* pEvent,
    std::function<void(TCallbackArgs...)> func)
{
  return eventSystem::CEventHandler{pEvent, func};
}

export template <typename T, typename... TCallbackArgs>
eventSystem::CEventHandler<TCallbackArgs...> createEventHandler(
    eventSystem::CEvent<TCallbackArgs...>* pEvent,
    T* obj,
    void (T::*method)(TCallbackArgs...))
{
  auto lambda = [obj, method](TCallbackArgs... args)
  {
    (obj->*method)(args...);
  };
  return eventSystem::CEventHandler<TCallbackArgs...>{pEvent, lambda};
}

export template <typename TCallable, typename... TCallbackArgs>
  requires std::is_invocable_v<TCallable, TCallbackArgs...>
eventSystem::CEventHandler<TCallbackArgs...> createEventHandler(eventSystem::CEvent<TCallbackArgs...>* pEvent, TCallable callable)
{
  return eventSystem::CEventHandler<TCallbackArgs...>{pEvent, std::function<void(TCallbackArgs...)>{callable}};
}

export template <typename... TCallbackArgs>
using EventHandler = eventSystem::CEventHandler<TCallbackArgs...>;