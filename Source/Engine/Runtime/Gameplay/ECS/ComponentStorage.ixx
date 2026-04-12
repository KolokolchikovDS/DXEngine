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

     const TComponent* data() const noexcept { return m_components.data(); }
     TComponent* data() noexcept { return m_components.data(); }
     const TComponent& dataRef() const noexcept { return *m_components.data(); }
     TComponent& dataRef() noexcept { return *m_components.data(); }
     const FVector<TComponent>& storageRef() const noexcept { return m_components; }
     FVector<TComponent>& storageRef() noexcept { return m_components; }
     size_t size() const noexcept { return m_components.size(); }
     void push_back(const TComponent& comp = {}) { m_components.push_back(comp); }
     void push_back(TComponent&& comp = {}) { m_components.push_back(std::move(comp)); }
     void pop_back() noexcept { m_components.pop_back(); }
     void reserve(size_t capacity) { m_components.reserve(capacity); }
     void resize(size_t size) { m_components.resize(size); }
     const TComponent& operator[](const size_t idx) const noexcept { return m_components[idx]; }
     TComponent& operator[](const size_t idx) noexcept { return m_components[idx]; }
     void swapElems(const size_t idx1, const size_t idx2) { std::swap(m_components[idx1], m_components[idx2]); }
     void clear() noexcept { m_components.clear(); }

  private:
    FVector<TComponent> m_components;
  };
}