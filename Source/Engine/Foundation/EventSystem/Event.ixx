export module Engine.Foundation.EventSystem:Event;
import <cstdint>;
import <functional>;
import <vector>;
import <type_traits>;
import <ranges>;
import Engine.Foundation.Logger;


namespace eventSystem
{
  export template <typename... TCallBackArgs>
    requires (std::is_arithmetic_v<TCallBackArgs> && ...)
  class CEvent
  {
  public:
    CEvent()                                 = default;
    CEvent(const CEvent&)                    = delete;
    CEvent& operator=(const CEvent&)         = delete;
    CEvent(CEvent&& rhs) noexcept            = delete;
    CEvent& operator=(CEvent&& rhs) noexcept = delete;

    template <typename... TAttachCallBackArgs>
      requires(sizeof...(TCallBackArgs) == sizeof...(TAttachCallBackArgs) &&
               (std::is_convertible_v<TAttachCallBackArgs, TCallBackArgs> && ...))
    std::int32_t attach(std::function<void(TAttachCallBackArgs...)> func)
    {
      const auto id = getId();
      m_activeIndices.push_back(id);
      m_callBacks.emplace_back(func);
      return id;
    }

    inline void detach(std::int32_t id)
    {
      const auto it = std::ranges::find(m_activeIndices, id);
      if (it == m_activeIndices.end())
      {
        logWarning("CEvent::detach(): activeIndices not contain this id: ", id);
        return;
      }
      if (id > m_callBacks.size() - 1)
      {
        logWarning("CEvent::detach(): id greater then callBacks size: ", id);
        return;
      }
      m_activeIndices.erase(it);
      m_callBacks[id] = std::function<void(TCallBackArgs...)>{};
    }

    inline void invokeAll(TCallBackArgs... args) const
    {
      if (m_activeIndices.empty())
      {
        logWarning("CEvent::invokeAll(): Active Indices is Empty");
        return;
      }
      for (const auto& i : m_activeIndices)
      {
        if (i > m_callBacks.size() - 1)
        {
          logWarning("CEvent::invokeAll(): Invalid callback index");
          continue;
        }
        std::invoke(m_callBacks[i], args...);
      }
    }

    inline void clear() noexcept
    {
      m_activeIndices.clear();
      m_callBacks.clear();
    }

    inline bool isEmpty() const noexcept { return m_activeIndices.empty(); }

    inline int numAttachedFunc() const noexcept { return m_activeIndices.size(); }

  private:
    inline std::int32_t getId() noexcept { return m_id++; }

    std::int32_t m_id = 0;
    std::vector<std::int32_t> m_activeIndices{};
    std::vector<std::function<void(TCallBackArgs...)>> m_callBacks{};
  };
}