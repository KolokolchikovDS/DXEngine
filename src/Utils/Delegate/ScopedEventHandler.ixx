export module MScopedEventHandler;
import MEventManager;
import <optional>;
import <string>;

namespace delegate
{
  export class CScopedEventHandler
  {
    std::optional<std::int32_t> m_callBackId{};
    std::string m_eventName{};

  public:
    CScopedEventHandler() {}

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
    explicit CScopedEventHandler(const std::string_view eventName, void (*func)(TCallbackArgs...)) : m_eventName(eventName)
    {
      attachImpl(m_eventName, func);
    }

    template <typename T, typename... TCallbackArgs>
    explicit CScopedEventHandler(const std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...)) : m_eventName(eventName)
    {
      attachImpl(m_eventName, obj, method);
    }

    template <typename... TCallbackArgs>
    void attach(const std::string_view eventName, void (*func)(TCallbackArgs...))
    {
      if (isInitialized())
        detach();

      m_eventName = eventName;
      attachImpl(m_eventName, func);
    }

    template <typename T, typename... TCallbackArgs>
    void attach(const std::string_view eventName, T* obj, void (T::*method)(TCallbackArgs...))
    {
      if (isInitialized())
        detach();

      m_eventName = eventName;
      attachImpl(m_eventName, obj, method);
    }

    inline void detach()
    {
      if (!isInitialized())
        return;
      getEventManager().detachFromEvent(m_eventName, m_callBackId.value());
      m_eventName  = "";
      m_callBackId = std::nullopt;
    }

    inline bool isInitialized() const { return m_callBackId.has_value(); }

  private:
    template <typename... TCallbackArgs>
    void attachImpl(const std::string_view eventName, TCallbackArgs&&... args)
    {
      m_callBackId = getEventManager().attachToEvent(eventName, std::forward<TCallbackArgs>(args)...);
    }
    
  }; // CScopedEventHandler
  
}

