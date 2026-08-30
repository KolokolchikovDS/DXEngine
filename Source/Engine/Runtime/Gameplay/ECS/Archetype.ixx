module;
#include <tbb/tbb.h>
#include <optional>
#include <string_view>
#include <tuple>

export module Engine.Runtime.Gameplay.Ecs.Archetype;

import Engine.Runtime.Gameplay.Ecs.ComponentStorage;
import Engine.Runtime.Gameplay.Ecs.EntityView;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Foundation.EntityId;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.TbbUtils;


export namespace ecs
{
  enum class EExecutePolicy
  {
    Parallel,
    Sequenced
  };

  
  template <typename... TComponents>
  class CArchetype
  {
    using Index = size_t;
    FHashMap<core::EntityId, Index> m_entities;
    FVector<core::EntityId> m_entityIDs;
    std::tuple<CComponentStorage<TComponents>...> m_storage;

    FString m_name;

  public:
    using ViewType = CEntityView<TComponents...>;

    constexpr CArchetype() = default;

    core::EntityId add(core::EntityId id, TComponents&&... args)
    {
      const auto index = m_entityIDs.size();

      m_entities.emplace(id, index);
      m_entityIDs.push_back(id);

      std::apply([&](auto&... storage) { (storage.push_back(std::move(args)), ...); }, m_storage);
      return id;
    }

    void remove(core::EntityId id)
    {
      if (m_entities.empty())
        return;

      if (auto it = m_entities.find(id); it != m_entities.end())
      {
        const auto idxToRemove = it->second;
        const auto lastIdx     = m_entityIDs.size() - 1;

        if (idxToRemove != lastIdx)
        {
          core::EntityId movedEntityId = m_entityIDs[lastIdx];
          std::apply([&](auto&... storage) { (storage.swapElems(idxToRemove, lastIdx), ...); }, m_storage);
          std::swap(m_entityIDs[idxToRemove], m_entityIDs[lastIdx]);
          m_entities[movedEntityId] = idxToRemove;
        }

        m_entities.erase(it);
        std::apply([&](auto&... storage) { (storage.pop_back(), ...); }, m_storage);
        m_entityIDs.pop_back();
      }
    }

    std::optional<ViewType> entityView(core::EntityId id)
    {
      if (auto it = m_entities.find(id); it != m_entities.end())
      {
        const auto index = it->second;
        return std::apply([&](auto&... storage) { return CEntityView<TComponents...>{id, storage[index]...}; }, m_storage);
      }
      return std::nullopt;
    }

    template <typename TComponent>
    TComponent* component(core::EntityId id)
    {
      return componentImpl<TComponent>(*this, id);
    }

    template <typename TComponent>
    const TComponent* component(core::EntityId id) const
    {
      return componentImpl<TComponent>(*this, id);
    }

    template <typename... TComponents, typename Func>
    void forEach(Func func, EExecutePolicy policy)
    {
      static_assert(
          (loc_contains_v<TComponents, TComponents...> && ...),
          "CArchetype::forEach<Ts...>: One or more requested components are missing in this CArchetype.");

      if (m_entityIDs.size() == 0)
        return;

      auto storages = std::forward_as_tuple(getStorage<TComponents>().storageRef()...);

      if (policy ==  EExecutePolicy::Parallel)
        utils::parallelFor(m_entityIDs, [&](const auto idx) { func(m_entityIDs[idx], std::get<FVector<TComponents>&>(storages)[idx]...); });
      else
      {
        const size_t count = m_entityIDs.size();
        for (size_t index = 0; index < count; ++index)
          func(m_entityIDs[index], std::get<FVector<TComponents>&>(storages)[index]...);
      }
    }

    void setName(std::string_view name) { m_name = FString{name}; }

    void clear() noexcept
    {
      m_entities.clear();
      m_entityIDs.clear();
      std::apply([](auto&... storage) { (storage.clear(), ...); }, m_storage);
    }

  private:
    template <typename Component>
    auto& getStorage() noexcept
    {
      return std::get<CComponentStorage<Component>>(m_storage);
    }

    template <typename Component>
    const auto& getStorage() const noexcept
    {
      return std::get<CComponentStorage<Component>>(m_storage);
    }

    template <typename TComponent, typename TSelf>
    static auto* componentImpl(TSelf& self, core::EntityId id)
    {
      static_assert(
          loc_contains_v<TComponent, TComponents...>,
          "CArchetype::component<T>: Type T is not part of this CArchetype definition.");
      if (auto it = self.m_entities.find(id); it != self.m_entities.end())
      {
        const auto index = it->second;
        return &(self.template getStorage<TComponent>()[index]);
      }
      return static_cast<decltype(&(self.template getStorage<TComponent>()[0]))>(nullptr);
    }
  };
}