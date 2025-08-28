export module MDelegate;
import <cstdint>;
import <functional>;
import <unordered_map>;


namespace delegate
{
  export class IBaseDelegate
  {
  public:
    IBaseDelegate()          = default;
    virtual ~IBaseDelegate() = default;
  };

  export template <typename... TCallBackArgs>
  class CDelegate : public IBaseDelegate
  {
  public:
    using CallBackFunction = std::function<void(TCallBackArgs...)>;
    using CallBackMap      = std::unordered_map<std::int32_t, CallBackFunction>;

  private:
    std::int32_t m_id = 0;
    CallBackMap m_callBacksMap{};

  public:
    CDelegate() = default;

    CDelegate(const CDelegate&)            = delete;
    CDelegate& operator=(const CDelegate&) = delete;

    CDelegate(CDelegate&& other) noexcept : m_id(other.m_id), m_callBacksMap(std::move(other.m_callBacksMap)) {}

    CDelegate& operator=(CDelegate&& other) noexcept
    {
      if (this != &other)
      {
        m_id           = other.m_id;
        m_callBacksMap = std::move(other.m_callBacksMap);
      }
      return *this;
    }

    inline std::int32_t attach(CallBackFunction func)
    {
      auto id = getId();
      m_callBacksMap.emplace(id, func);
      return id;
    }

    template <typename T>
    inline std::int32_t attach(T* obj, void (T::*method)(TCallBackArgs...))
    {
      auto id     = getId();
      auto lambda = [obj, method](TCallBackArgs... args)
      {
        (obj->*method)(std::forward<TCallBackArgs>(args)...);
      };
      m_callBacksMap.emplace(id, std::move(lambda));
      return id;
    }

    inline void detach(std::int32_t id) { m_callBacksMap.erase(id); }

    inline void invokeAll(const TCallBackArgs&... args) const
    {
      for (const auto& [id, func] : m_callBacksMap)
        std::invoke(func, args...);
    }

    inline void clear() noexcept { m_callBacksMap.clear(); }

    inline bool isEmpty() const noexcept { return m_callBacksMap.empty(); }

  private:
    constexpr std::int32_t getId() noexcept { return m_id++; }
  };
} // namespace Delegate
