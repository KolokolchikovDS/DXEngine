export module MEventSystem;
export import :MEvent;
export import :MEventHandler;
export import :MEventStorage;
import <concepts>;

export template <typename... TCallbackArgs>
using Event = eventSystem::CEvent<TCallbackArgs...>;

export using EventHandler = eventSystem::CEventHandler;

export eventSystem::SEventStorage& getEventStorage() noexcept
{
  return eventSystem::g_eventStorage;
}

export template <typename... TCallbackArgs>
eventSystem::CEventHandler<TCallbackArgs...> createEventHandler(Event<TCallbackArgs...>* pEvent, std::function<void(TCallbackArgs...)> func)
{
  return eventSystem::CEventHandler{pEvent, func};
}

export template <typename T, typename... TCallbackArgs>
eventSystem::CEventHandler<TCallbackArgs...> createEventHandler(Event<TCallbackArgs...>* pEvent, T* obj, void (T::*method)(TCallbackArgs...))
{
  auto lambda = [obj, method](TCallbackArgs... args)
  {
    (obj->*method)(args...);
  };
  return eventSystem::CEventHandler<TCallbackArgs...>{pEvent, lambda};
}

export template <typename TCallable, typename... TCallbackArgs>
  requires std::is_invocable_v<TCallable, TCallbackArgs...>
eventSystem::CEventHandler<TCallbackArgs...> createEventHandler(Event<TCallbackArgs...>* pEvent, TCallable callable)
{
  return eventSystem::CEventHandler<TCallbackArgs...>{pEvent, std::function<void(TCallbackArgs...)>{callable}};
}