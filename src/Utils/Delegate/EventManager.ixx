export module MEventManager;
import MDelegate;
import MLogger;
import <memory>;
import <optional>;
import <string>;
import <unordered_map>;


namespace delegate
{
  class CEventManager
  {
    using EventMap = std::unordered_map<std::string_view, std::unique_ptr<IBaseDelegate>>;
    EventMap m_eventMap;

  public:
    CEventManager()                                    = default;
    CEventManager(const CEventManager&)                = delete;
    CEventManager(CEventManager&&) noexcept            = delete;
    CEventManager& operator=(const CEventManager&)     = delete;
    CEventManager& operator=(CEventManager&&) noexcept = delete;
    ~CEventManager()                                   = default;

    template <typename... TCallbackArgs>
    void createEvent(std::string_view eventName)
    {
      if (hasEvent(eventName))
        return;
      auto dg = std::make_unique<delegate::CDelegate<TCallbackArgs...>>();
      m_eventMap.emplace(eventName, std::move(dg));
    }

    template <typename... TCallbackArgs>
    void invokeAllEventSubscribers(std::string_view eventName, TCallbackArgs&&... args)
    {
      auto dg = getDelegate<TCallbackArgs...>(eventName);
      if (dg && !dg->isEmpty())
        dg->invokeAll(std::forward<TCallbackArgs>(args)...);
      else
        logError("An event named  ", eventName, "  doesn't exist");
    }

    template <typename... TCallbackArgs>
    void clearEvent(std::string_view eventName)
    {
      if (auto dg = getDelegate<TCallbackArgs...>(eventName))
        dg->clear();
    }

    template <typename... TCallbackArgs>
    std::optional<bool> isEventEmpty(std::string_view eventName)
    {
      if (auto dg = getDelegate<TCallbackArgs...>(eventName))
        return dg->isEmpty();
      return std::nullopt;
    }

    template <typename... TCallbackArgs>
    std::int32_t attachToEvent(std::string_view eventName, void (*func)(TCallbackArgs...))
    {
      if (auto dg = getDelegate<TCallbackArgs...>(eventName))
        return dg->attach(func);
      else
      {
        createEvent(eventName);
        auto newDg = getDelegate<TCallbackArgs...>(eventName);
        return newDg->attach(func);
      }
    }

    template <typename T, typename... TCallbackArgs>
    std::int32_t attachToEvent(std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...))
    {
      if (auto dg = getDelegate<TCallbackArgs...>(eventName))
        return dg->attach(obj, method);
      else
      {
        createEvent(eventName);
        auto newDg = getDelegate<TCallbackArgs...>(eventName);
        return newDg->attach(obj, method);
      }
    }

    template <typename... TCallbackArgs>
    void detachFromEvent(std::string_view eventName, std::int32_t callBackID)
    {
      if (auto dg = getDelegate<TCallbackArgs...>(eventName))
        dg->detach(callBackID);
    }

    inline bool hasEvent(std::string_view eventName) const
    {
      if (!m_eventMap.contains(eventName))
      {
        logError("An event named  ", eventName, "  doesn't exist");
        return false;
      }
      return true;
    }

    template <typename... TCallbackArgs>
    CDelegate<TCallbackArgs...>* getDelegate(std::string_view eventName)
    {
      if (!hasEvent(eventName))
        return nullptr;
      return static_cast<CDelegate<TCallbackArgs...>*>(m_eventMap.at(eventName.data()).get());
    }
  };
  
  // Global event manager instance
    CEventManager g_eventManager{};
}

export delegate::CEventManager& getEventManager() noexcept
{
  return delegate::g_eventManager;
}