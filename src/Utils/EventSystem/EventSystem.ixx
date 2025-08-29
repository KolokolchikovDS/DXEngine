export module MEventSystem;
export import :MDelegate;
export import :MEventManager;
export import :MScopedEventHandler;
import <string>;

export template<typename ... TCallbackArgs>
using Delegate = eventSystem::CDelegate<TCallbackArgs ...>;

export using EventManager = eventSystem::CEventManager;

export using EventHandler = eventSystem::CScopedEventHandler;

export eventSystem::CEventManager& getEventManager()
{
  return eventSystem::getEventManager();
}

export eventSystem::CScopedEventHandler createEventHandler()
{
  return eventSystem::CScopedEventHandler{};
}

export template <typename... TCallbackArgs>
eventSystem::CScopedEventHandler createEventHandler(std::string_view eventName, std::function<void(TCallbackArgs...)> func)
{
  return  eventSystem::CScopedEventHandler{eventName, func};
}

export template <typename T, typename... TCallbackArgs>
eventSystem::CScopedEventHandler createEventHandler(std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...))
{
  return eventSystem::CScopedEventHandler{eventName, obj, method};
}

export template <typename... TCallBackArgs>
eventSystem::CDelegate<TCallBackArgs...> createDelegate()
{
  return eventSystem::CDelegate<TCallBackArgs...>{};
}