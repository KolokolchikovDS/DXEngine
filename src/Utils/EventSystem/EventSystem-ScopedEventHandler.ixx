export module MEventSystem:MScopedEventHandler;
import :MEventManager;
import <optional>;
import <string>;

namespace eventSystem
{
  export class CScopedEventHandler
  {
    std::optional<std::int32_t> m_oCallBackId{};
    std::string m_eventName{};

  public:
    CScopedEventHandler()                                          = default;
    CScopedEventHandler(const CScopedEventHandler&)                = delete;
    CScopedEventHandler(CScopedEventHandler&&) noexcept            = delete;
    CScopedEventHandler& operator=(const CScopedEventHandler&)     = delete;
    CScopedEventHandler& operator=(CScopedEventHandler&&) noexcept = delete;

    ~CScopedEventHandler()
    {
      if (isInitialized())
        detach();
    }

    template <typename... TCallbackArgs>
    explicit CScopedEventHandler(std::string_view eventName, std::function<void(TCallbackArgs...)> func) : m_eventName{eventName}
    {
      m_oCallBackId = getEventManager().attachToEvent(eventName, func);
    }

    template <typename T, typename... TCallbackArgs>
    explicit CScopedEventHandler(std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...)) : m_eventName{eventName}
    {
      m_oCallBackId = attachMethod(eventName, obj, method);
    }

    template <typename... TCallbackArgs>
    void attach(std::string_view eventName, std::function<void(TCallbackArgs...)> func)
    {
      reinitialize(eventName);
      m_oCallBackId = getEventManager().attachToEvent(eventName, func);
    }

    template <typename T, typename... TCallbackArgs>
    void attach(std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...))
    {
      reinitialize(eventName);
      m_oCallBackId = attachMethod(eventName, obj, method);
    }

    inline void detach()
    {
      if (!isInitialized())
        return;
      getEventManager().detachFromEvent(m_eventName, m_oCallBackId.value());
      m_eventName.clear();
      m_oCallBackId.reset();
    }

    inline bool isInitialized() const { return m_oCallBackId.has_value(); }

  private:
    template <typename T, typename... TCallbackArgs>
    std::int32_t attachMethod(std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...))
    {
      auto lambda = [obj, method](TCallbackArgs&&... args)
      {
        (obj->*method)(std::forward<TCallbackArgs>(args)...);
      };
      return getEventManager().attachToEvent(eventName, std::function<void(TCallbackArgs...)>{lambda});
    }

    void reinitialize(std::string_view eventName)
    {
      if (isInitialized())
        detach();
      m_eventName = eventName;
    }

  }; // CScopedEventHandler

}
