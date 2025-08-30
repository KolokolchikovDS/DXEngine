export module MEventSystem;
export import :MEvent;
export import :MEventManager;
export import :MScopedEventHandler;
import <string>;

export template<typename ... TCallbackArgs>
using Event = eventSystem::CEvent<TCallbackArgs ...>;

export using EventManager = eventSystem::CEventManager;

export using EventHandler = eventSystem::CEventHandler;

export eventSystem::CEventManager& getEventManager()
{
  return eventSystem::getEventManager();
}

export eventSystem::CEventHandler createEventHandler()
{
  return eventSystem::CEventHandler{};
}

export template <typename... TCallbackArgs>
eventSystem::CEventHandler createEventHandler(std::string_view eventName, std::function<void(TCallbackArgs...)> func)
{
  return  eventSystem::CEventHandler{eventName, func};
}

export template <typename T, typename... TCallbackArgs>
eventSystem::CEventHandler createEventHandler(std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...))
{
  return eventSystem::CEventHandler{eventName, obj, method};
}

export template <typename... TCallBackArgs>
eventSystem::CEvent<TCallBackArgs...> createDelegate()
{
  return eventSystem::CEvent<TCallBackArgs...>{};
}