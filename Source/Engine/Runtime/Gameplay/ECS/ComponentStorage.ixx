module;
#include "Core/AttributeMacros.h"
#include <algorithm>
export module Engine.Runtime.Gameplay.Ecs.ComponentStorage;

import Engine.Foundation.CoreTypes;

export namespace ecs
{
  template <typename TComponent>
  class ComponentStorage
  {
  public:
    using component_type = TComponent;

    constexpr ComponentStorage() = default;
    constexpr ComponentStorage(size_t capacity) { m_components.reserve(capacity); }

    ND_INLINE_CONSTEXPR const TComponent* data() const noexcept { return m_components.data(); }
    ND_INLINE_CONSTEXPR TComponent* data() noexcept { return m_components.data(); }

    ND_INLINE_CONSTEXPR const TComponent& dataRef() const noexcept { return *m_components.data(); }
    ND_INLINE_CONSTEXPR TComponent& dataRef() noexcept { return *m_components.data(); }

    ND_INLINE_CONSTEXPR const FVector<TComponent>& storageRef() const noexcept { return m_components; }
    ND_INLINE_CONSTEXPR FVector<TComponent>& storageRef() noexcept { return m_components; }

    ND_INLINE_CONSTEXPR size_t size() const noexcept { return m_components.size(); }

    INLINE_CONSTEXPR void push_back(const TComponent& comp = {}) { m_components.push_back(comp); }
    INLINE_CONSTEXPR void push_back(TComponent&& comp = {}) { m_components.push_back(std::move(comp)); }
    INLINE_CONSTEXPR void pop_back() noexcept { m_components.pop_back(); }

    INLINE_CONSTEXPR void reserve(size_t capacity) { m_components.reserve(capacity); }
    INLINE_CONSTEXPR void resize(size_t size) { m_components.resize(size); }

    ND_INLINE_CONSTEXPR const TComponent& operator[](const size_t idx) const noexcept { return m_components[idx]; }
    ND_INLINE_CONSTEXPR TComponent& operator[](const size_t idx) noexcept { return m_components[idx]; }

    INLINE_CONSTEXPR void swapElems(const size_t idx1, const size_t idx2) { std::swap(m_components[idx1], m_components[idx2]); }

    INLINE_CONSTEXPR void clear() noexcept { m_components.clear(); }

  private:
    FVector<TComponent> m_components;
  };
}