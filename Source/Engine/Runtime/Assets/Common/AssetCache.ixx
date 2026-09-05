module;
#include <utility>
export module Engine.Runtime.Assets.AssetCache;

import Engine.Foundation.CoreTypes;

namespace asset
{
  export template <typename TKey, typename TValue>
  class CAssetCache
  {
  public:
    TValue* get(const TKey& key) noexcept
    {
      if (auto it = m_entries.find(key); it != m_entries.end())
        return &it->second;
      return nullptr;
    }

    const TValue* get(const TKey& key) const noexcept
    {
      if (auto it = m_entries.find(key); it != m_entries.end())
        return &it->second;
      return nullptr;
    }

    TValue* emplace(const TKey& key, TValue value)
    {
      auto [it, inserted] = m_entries.try_emplace(key, std::move(value));
      return &it->second;
    }

    size_t size() const noexcept { return m_entries.size(); }

  private:
    FHashFlatMap<TKey, TValue> m_entries;
  };
}