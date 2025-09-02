export module Engine.Foundation.EventSystem:EventHandler;
import :Event;
import <optional>;

namespace eventSystem
{
  export template <typename... TCallBackArgs>
  class CEventHandler
  {
    using EventTypePtr = CEvent<TCallBackArgs...>*;

  public:
    CEventHandler(const CEventHandler&)            = delete;
    CEventHandler& operator=(const CEventHandler&) = delete;

    CEventHandler(CEventHandler&& rhs) noexcept
      : m_oOwnCallBackId(std::move(rhs.m_oOwnCallBackId))
    {
    }

    CEventHandler& operator=(CEventHandler&& rhs) noexcept
    {
      m_oOwnCallBackId = std::move(rhs.m_oOwnCallBackId);
      return *this;
    }

    ~CEventHandler()
    {
      if (isAttached())
        detach();
    }

    explicit CEventHandler(EventTypePtr pEvent, std::function<void(TCallBackArgs...)> func)
    {
      m_oRelatedEventPtr = pEvent;
      m_oOwnCallBackId   = pEvent->attach(func);
    }

    inline void detach()
    {
      if (!isAttached())
        return;
      m_oRelatedEventPtr.value()->detach(m_oOwnCallBackId.value());
      m_oOwnCallBackId.reset();
      m_oRelatedEventPtr.reset();
    }

    inline bool isAttached() const { return m_oOwnCallBackId.has_value() && m_oRelatedEventPtr.has_value(); }

  private:
    std::optional<std::int32_t> m_oOwnCallBackId;
    std::optional<EventTypePtr> m_oRelatedEventPtr;
  };
}