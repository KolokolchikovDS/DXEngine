module;
#include "Core/AttributeMacros.h"
export module Engine.Runtime.Gameplay.Ecs.World;

import Engine.Runtime.Gameplay.Ecs.Archetype;
import Engine.Runtime.Gameplay.Ecs.Component;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;
import Engine.Runtime.Gameplay.Ecs.Entity;

import Engine.Foundation.TupleUtils;
import Engine.Foundation.CoreTypes;

import <optional>;
import <string_view>;
import <tuple>;


export namespace ecs
{
  template <typename... Archetypes>
  class World
  {
    std::tuple<Archetypes...> m_archetypes;

    FArray<void*, sizeof...(Archetypes)> m_archetypePtrs;

    using ArchetypeIdx = size_t;
    FHashMap<EntityId, ArchetypeIdx> m_entityArchetypes;

  public:
    template <typename... TNames>
      requires(sizeof...(TNames) == sizeof...(Archetypes)) && (std::is_convertible_v<TNames, std::string_view> && ...)
    constexpr explicit World(TNames&&... names)
    {
      initArchetypePtrs(std::make_index_sequence<sizeof...(Archetypes)>{});
      setNames(std::forward<TNames>(names)...);
    }

    template <typename TArch, typename... TComponents>
      requires AnyOf<TArch, Archetypes...> && ExactComponentOrder<TArch, TComponents...>
    INLINE_CONSTEXPR EntityId add(TComponents&&... comps) noexcept
    {
      static_assert(
          ExactComponentOrder<TArch, TComponents...>,
          "ECS Error: Arguments passed to add() do not match Archetype components strict order or types.");

      auto id            = nextEntityId();
      constexpr auto idx = utils::index_of_v<TArch, Archetypes...>;
      m_entityArchetypes.emplace(id, idx);
      return std::get<idx>(m_archetypes).add(id, std::forward<TComponents>(comps)...);
    }

    INLINE_CONSTEXPR void remove(EntityId id) noexcept
    {
      if (const auto it = m_entityArchetypes.find(id); it != m_entityArchetypes.end())
      {
        const auto archIndex = it->second;
        utils::visitTupleAt(m_archetypes, archIndex, [id](auto& arch) { arch.remove(id); });
        m_entityArchetypes.erase(it);
      }
    }

    INLINE_CONSTEXPR size_t entityCount() const noexcept { return m_entityArchetypes.size(); }

    template <typename TArch>
      requires AnyOf<TArch, Archetypes...>
    ND_INLINE_CONSTEXPR std::optional<typename TArch::ViewType> tryGetView(EntityId id)
    {
      static_assert(AnyOf<TArch, Archetypes...>, "World::tryGetView: The requested Archetype type is not registered in this World.");

      auto it = m_entityArchetypes.find(id);
      if (it == m_entityArchetypes.end())
        return std::nullopt;

      constexpr auto requestedIdx = utils::index_of_v<TArch, Archetypes...>;
      const auto realIdx          = it->second;

      if (realIdx != requestedIdx)
        return std::nullopt;

      return std::get<TArch>(m_archetypes).entityView(id);
    }

    template <typename TArch>
      requires AnyOf<TArch, Archetypes...>
    ND_INLINE_CONSTEXPR std::optional<const TArch::ViewType> tryGetView(EntityId id) const 
    { // TODO: remove copy paste.
      static_assert(AnyOf<TArch, Archetypes...>, "World::tryGetView: The requested Archetype type is not registered in this World.");

      auto it = m_entityArchetypes.find(id);
      if (it == m_entityArchetypes.end())
        return std::nullopt;

      constexpr auto requestedIdx = utils::index_of_v<TArch, Archetypes...>;
      const auto realIdx          = it->second;

      if (realIdx != requestedIdx)
        return std::nullopt;

      return std::get<TArch>(m_archetypes).entityView(id);
    }

    template <typename TComponent>
      requires IsComponent<TComponent>
    ND_INLINE_CONSTEXPR bool hasComponent(EntityId id) const
    {
      bool found = false;
      accessComponentImpl<TComponent>(m_archetypes, id, [&](const auto&) { found = true; });
      return found;
    }

    template <typename TComponent>
      requires IsComponent<TComponent>
    ND_INLINE_CONSTEXPR TComponent* getComponent(EntityId id)
    {
      static_assert(IsComponent<TComponent>, "Invalid Component type.");
      TComponent* pResult = nullptr;
      accessComponentImpl<TComponent>(m_archetypes, id, [&](auto& arch) { pResult = arch.template component<TComponent>(id); });
      return pResult;
    }

    template <typename TComponent>
      requires IsComponent<TComponent>
    ND_INLINE_CONSTEXPR const TComponent* getComponent(EntityId id) const
    {
      static_assert(IsComponent<TComponent>, "Invalid Component type.");
      const TComponent* pResult = nullptr;
      accessComponentImpl<TComponent>(m_archetypes, id, [&](const auto& arch) { pResult = arch.template component<TComponent>(id); });
      return pResult;
    }

    template <typename T1, typename... TRest, typename Func>
      requires AllAreComponents<T1, TRest...>
    INLINE_CONSTEXPR void forEach(Func&& func)
    {
      static_assert(AllAreComponents<T1, TRest...>, "World::forEach<Ts...>: One or more template arguments are not valid Components.");

      forEachImpl<T1, TRest...>(func);
    }

    template <typename Func>
      requires ValidEcsSystem<Func>
    INLINE_CONSTEXPR void forEach(Func&& func)
    {
      static_assert(
          ValidEcsSystem<Func>,
          "World::forEach(lambda): System signature mismatch. Expected (EntityId, CompA&, CompB&, ...). "
          "Make sure the lambda arguments are valid Components and references.");

      using FunctorType = std::remove_reference_t<Func>;
      using Traits      = function_traits<decltype(&FunctorType::operator())>;
      callEachHelper(func, (typename Traits::args_tuple*)nullptr);
    }

    template <typename Func>
    INLINE_CONSTEXPR void visitEntity(EntityId id, Func&& func)
    {
      auto it = m_entityArchetypes.find(id);
      if (it == m_entityArchetypes.end())
        return;

      utils::visitTupleAt(
          m_archetypes,
          it->second,
          [&](auto& arch)
          {
            if (auto oView = arch.entityView(id))
              func(*oView);
          });
    }

    friend std::ostream& operator<<(std::ostream& os, const World& world)
    {
      os << "=== World Dump ===\n";
      std::apply([&](const auto&... arch) { ((os << arch << "\n"), ...); }, world.m_archetypes);
      return os;
    }

    std::ostream& printEntity(std::ostream& os, EntityId id)
    {
      auto it = m_entityArchetypes.find(id);
      if (it == m_entityArchetypes.end())
      {
        os << "Entity " << id << " not found in World.\n";
        return os;
      }
      const size_t archIndex = it->second;
      utils::visitTupleAt(m_archetypes, archIndex, [&](const auto& arch) { arch.printEntity(os, id); });
      return os;
    }

    INLINE_CONSTEXPR void clear()
    {
      m_entityArchetypes.clear();
      std::apply([](auto&... arch) { (arch.clear(), ...); }, m_archetypes);
    }

    ND_INLINE_CONSTEXPR bool exists(EntityId id) const noexcept { return m_entityArchetypes.contains(id); }

  private:
    template <typename... TComponents, typename Func>
    INLINE_CONSTEXPR void forEachImpl(Func func)
    {
      std::apply(
          [&](auto&... arch) { (processArchetype<std::remove_reference_t<decltype(arch)>, TComponents...>(arch, func), ...); },
          m_archetypes);
    }

    template <typename Func, typename... Args>
    INLINE_CONSTEXPR void callEachHelper(Func&& func, std::tuple<EntityId, Args...>*)
    {
      forEachImpl<std::remove_cvref_t<Args>...>(std::forward<Func>(func));
    }

    template <typename TArch, typename... TComponents, typename Func>
    INLINE_CONSTEXPR void processArchetype(TArch& arch, Func& func)
    {
      if constexpr (HasAllComponents<TArch, TComponents...>)
        arch.template forEach<TComponents...>(func);
    }

    template <size_t... I>
    INLINE_CONSTEXPR void initArchetypePtrs(std::index_sequence<I...>)
    {
      ((m_archetypePtrs[I] = &std::get<I>(m_archetypes)), ...);
    }

    template <typename... TNames>
      requires(StringViewLike<TNames> && ...)
    INLINE_CONSTEXPR void setNames(TNames&&... names)
    {
      static_assert(sizeof...(TNames) == sizeof...(Archetypes), "World::setNames: Argument count mismatch.");

      [&]<size_t... Is>(std::index_sequence<Is...>)
      {
        auto names_tuple = std::forward_as_tuple(std::forward<TNames>(names)...);
        (std::get<Is>(m_archetypes).setName(std::get<Is>(names_tuple)), ...);
      }(std::make_index_sequence<sizeof...(Archetypes)>{});
    }

    template <typename TComponent, typename Tuple, typename Func>
    INLINE_CONSTEXPR void accessComponentImpl(Tuple&& tup, EntityId id, Func&& action) const
    {
      auto it = m_entityArchetypes.find(id);
      if (it == m_entityArchetypes.end())
        return;

      utils::visitTupleAt(
          std::forward<Tuple>(tup),
          it->second,
          [&](auto&& arch)
          {
            using ArchType = std::remove_cvref_t<decltype(arch)>;
            if constexpr (archetype_traits<ArchType>::template has_component<TComponent>)
              action(std::forward<decltype(arch)>(arch));
          });
    }
  };
}