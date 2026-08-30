module;
#include <optional>
#include <functional>
export module Engine.Foundation.EventHandler;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Event;


namespace eventSystem
{
  export template <typename... TCallBackArgs>
  class CEventHandler
  {
    using EventTypePtr = CEvent<TCallBackArgs...>*;

  public:
    CEventHandler() = default;

    CEventHandler(EventTypePtr pEvent, std::function<void(TCallBackArgs...)> func)
    {
      m_oRelatedEventPtr = pEvent;
      m_oOwnCallBackId   = pEvent->attach(func);
    }

    CEventHandler(const CEventHandler&)            = delete;
    CEventHandler& operator=(const CEventHandler&) = delete;

    CEventHandler(CEventHandler&& rhs) noexcept
      : m_oOwnCallBackId{std::exchange(rhs.m_oOwnCallBackId, {})},
        m_oRelatedEventPtr{std::exchange(rhs.m_oRelatedEventPtr, {})}
    {
    }

    CEventHandler& operator=(CEventHandler&& rhs) noexcept
    {
      if (this != &rhs)
      {
        if (isAttached())
          detach();

        m_oOwnCallBackId   = std::exchange(rhs.m_oOwnCallBackId, {});
        m_oRelatedEventPtr = std::exchange(rhs.m_oRelatedEventPtr, {});
      }
      return *this;
    }

    ~CEventHandler()
    {
      if (isAttached())
        detach();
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
    std::optional<uint64> m_oOwnCallBackId;
    std::optional<EventTypePtr> m_oRelatedEventPtr;
  };
}