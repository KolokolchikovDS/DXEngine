export module Engine.Foundation.EventSystem:Event;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import <functional>;
import <vector>;
import <type_traits>;
import <ranges>;
import <cassert>;


namespace eventSystem
{
  export template <typename... TCallBackArgs>
    requires (std::is_arithmetic_v<TCallBackArgs> && ...)
  class CEvent
  {
  public:
    CEvent(std::string_view name) : m_name(name) {}
    CEvent(const CEvent&)                    = delete;
    CEvent& operator=(const CEvent&)         = delete;
    CEvent(CEvent&& rhs) noexcept            = delete;
    CEvent& operator=(CEvent&& rhs) noexcept = delete;

    template <typename... TAttachCallBackArgs>
      requires(sizeof...(TCallBackArgs) == sizeof...(TAttachCallBackArgs) &&
               (std::is_convertible_v<TAttachCallBackArgs, TCallBackArgs> && ...))
    uint64 attach(std::function<void(TAttachCallBackArgs...)> func)
    {
      const auto id = getId();
      m_activeIndices.push_back(id);
      m_callBacks.push_back(std::move(func));
      return id;
    }

    inline void detach(uint64 id)
    {
      const auto it = std::ranges::find(m_activeIndices, id);
      if (it == m_activeIndices.end())
      {
        logWarning(m_name, "::detach(): active indices do not contain id:  ", id);
        return;
      }
      if (id >= m_callBacks.size())
      {
        logWarning(m_name, "::detach(): id out of range:  ", id);
        return;
      }
      m_activeIndices.erase(it);
      m_callBacks[id] = std::function<void(TCallBackArgs...)>{};
    }

    inline void invokeAll(TCallBackArgs... args) const
    {
      if (m_activeIndices.empty())
      {
        logWarning(m_name, "::invokeAll(): no active handlers");
        return;
      }
      for (auto id : m_activeIndices)
      {
        if (id < 0 || static_cast<size_t>(id) >= m_callBacks.size())
        {
          logWarning(m_name,"::invokeAll(): Invalid callback index");
          continue;
        }
        if (!m_callBacks[id])
        {
          logWarning(m_name, "::invokeAll(): callback is empty for id: ", id);
          continue;
        }
        std::invoke(m_callBacks[id], args...);
      }
    }

    inline void clear() noexcept
    {
      m_activeIndices.clear();
      m_callBacks.clear();
    }

    inline bool isEmpty() const noexcept { return m_activeIndices.empty(); }

    inline size_t size() const noexcept { return m_activeIndices.size(); }

  private:
    inline uint64 getId() noexcept { return m_id++; }

    FString m_name;
    uint64 m_id = 0;
    FVector<uint64> m_activeIndices{};
    FVector<std::function<void(TCallBackArgs...)>> m_callBacks{};
  };
}