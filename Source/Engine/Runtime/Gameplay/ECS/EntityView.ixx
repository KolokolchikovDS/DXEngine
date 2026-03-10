module;
#include "Core/AttributeMacros.h"
export module Engine.Runtime.Gameplay.Ecs.EntityView;

import Engine.Runtime.Gameplay.Ecs.TypeTraits;
import Engine.Foundation.EntityId;

import <cassert>;
import <tuple>;


export namespace ecs
{
  template <typename... Components>
  class EntityView
  {
  public:
    constexpr EntityView(core::EntityId id, Components&... components) : m_id{id}, m_comps{&components...} {}

    ND_INLINE_CONSTEXPR core::EntityId id() const noexcept { return m_id; }

    template <typename TComponent>
      requires AnyOf<TComponent, Components...>
    ND_INLINE_CONSTEXPR auto& get() noexcept
    {
      TComponent* ptr = std::get<TComponent*>(m_comps);
      assert(ptr != nullptr && "Attempting to access component on an invalid/empty EntityView!");
      return *ptr;
    }

    template <typename TComponent>
      requires AnyOf<TComponent, Components...>
    ND_INLINE_CONSTEXPR const auto& get() const noexcept
    {
      const TComponent* ptr = std::get<TComponent*>(m_comps);
      assert(ptr != nullptr && "Attempting to access component on an invalid/empty EntityView!");
      return *ptr;
    }

    template <typename TComponent>
      requires AnyOf<TComponent, Components...>
    ND_INLINE_CONSTEXPR TComponent* getPtr() noexcept
    {
      return std::get<TComponent*>(m_comps);
    }

    template <typename TComponent>
      requires AnyOf<TComponent, Components...>
    ND_INLINE_CONSTEXPR const TComponent* getPtr() const noexcept
    {
      return std::get<TComponent*>(m_comps);
    }

    template <typename TComponent>
    static constexpr bool hasComponent = (std::is_same_v<TComponent, Components> || ...);

     template <typename TComponent>
    ND_INLINE_CONSTEXPR TComponent* find() noexcept
    {
      if constexpr (hasComponent<TComponent>)
        return std::get<TComponent*>(m_comps);
      else
        return nullptr;
    }

    template <typename TComponent>
    ND_INLINE_CONSTEXPR const TComponent* find() const noexcept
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