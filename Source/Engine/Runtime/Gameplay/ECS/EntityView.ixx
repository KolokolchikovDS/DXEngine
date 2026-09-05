module;
#include <cassert>
#include <tuple>
export module Engine.Runtime.Gameplay.Ecs.EntityView;

import Engine.Runtime.Gameplay.Ecs.TypeTraits;
import Engine.Foundation.EntityId;


export namespace ecs
{
  template <typename... Components>
  class CEntityView
  {
  public:
    constexpr CEntityView(core::EntityId id, Components&... components)
      : m_id{id},
        m_comps{&components...}
    {
    }

    core::EntityId id() const noexcept { return m_id; }

    template <typename TComponent>
      requires contains_v<TComponent, Components...>
    auto& get() noexcept
    {
      TComponent* ptr = std::get<TComponent*>(m_comps);
      assert(ptr != nullptr && "Attempting to access component on an invalid/empty CEntityView!");
      return *ptr;
    }

    template <typename TComponent>
      requires contains_v<TComponent, Components...>
    const auto& get() const noexcept
    {
      const TComponent* ptr = std::get<TComponent*>(m_comps);
      assert(ptr != nullptr && "Attempting to access component on an invalid/empty CEntityView!");
      return *ptr;
    }

    template <typename TComponent>
      requires contains_v<TComponent, Components...>
    TComponent* getPtr() noexcept
    {
      return std::get<TComponent*>(m_comps);
    }

    template <typename TComponent>
      requires contains_v<TComponent, Components...>
    const TComponent* getPtr() const noexcept
    {
      return std::get<TComponent*>(m_comps);
    }

    template <typename TComponent>
    static constexpr bool hasComponent = (std::is_same_v<TComponent, Components> || ...);

    template <typename TComponent>
    TComponent* find() noexcept
    {
      if constexpr (hasComponent<TComponent>)
        return std::get<TComponent*>(m_comps);
      else
        return nullptr;
    }

    template <typename TComponent>
    const TComponent* find() const noexcept
    {
      if constexpr (hasComponent<TComponent>)
        return std::get<TComponent*>(m_comps);
      else
        return nullptr;
    }

  private:
    core::EntityId m_id = -1;
    std::tuple<Components*...> m_comps;
  };
}