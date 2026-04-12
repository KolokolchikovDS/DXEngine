module;
#include "Core/AttributeMacros.h"
#include <tbb/tbb.h>
export module Engine.Runtime.Gameplay.Ecs.Archetype;

import Engine.Runtime.Gameplay.Ecs.ComponentStorage;
import Engine.Runtime.Gameplay.Ecs.EntityView;
import Engine.Runtime.Gameplay.Ecs.TypeTraits;

import Engine.Foundation.EntityId;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import Engine.Foundation.TbbUtils;

import  <optional>;
import  <ostream>;
import  <string_view>;
import  <tuple>;


export namespace ecs
{
  enum class EExecutePolicy
  {
    Parallel,
    Sequenced
  };

  
  template <typename... TComponents>
  class Archetype
  {
    using Index = size_t;
    FHashMap<core::EntityId, Index> m_entities;
    FVector<core::EntityId> m_entityIDs;
    std::tuple<ComponentStorage<TComponents>...> m_storage;

    FString m_name;

  public:
    using ViewType = EntityView<TComponents...>;

    constexpr Archetype() = default;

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
        return std::apply([&](auto&... storage) { return EntityView<TComponents...>{id, storage[index]...}; }, m_storage);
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
          "Archetype::forEach<Ts...>: One or more requested components are missing in this Archetype.");

      if (m_entityIDs.size() == 0)
        return;

      auto storages = std::forward_as_tuple(getStorage<TComponents>().storageRef()...);

      if (policy ==  EExecutePolicy::Parallel)
        utils::parallelFor(m_entityIDs, [&](const auto idx) { func(m_entityIDs[idx], std::get<FVector<TComponents>&>(storages)[idx]...); });
      else
      {
        auto& ids     = m_entityIDs;
        const size_t count = ids.size();
        for (size_t i = 0; i < count; ++i)
          func(ids[i], std::get<FVector<TComponents>&>(storages)[i]...);
      }
    }

    void setName(std::string_view name) { m_name = FString{name}; }

    friend std::ostream& operator<<(std::ostream& os, const Archetype<TComponents...>& arch)
    {
      utils::formatToStream(os, "Archetype: {} (Count: {})\n", arch.m_name, arch.m_entityIDs.size());

      const size_t count = arch.m_entityIDs.size();
      for (size_t i = 0; i < count; ++i)
        arch.printEntity(os, arch.m_entityIDs[i]);

      return os;
    }

    std::ostream& printEntity(std::ostream& os, core::EntityId id) const
    {
      auto it = m_entities.find(id);
      if (it == m_entities.end())
        return os;

      const size_t index = it->second;
      utils::formatToStream(os, "Entity {} in {}: ", id, m_name);
      std::apply([&](const auto&... storage) { ((os << storage[index] << " "), ...); }, m_storage);
      os << "\n";
      return os;
    }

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
      return std::get<ComponentStorage<Component>>(m_storage);
    }

    template <typename Component>
    const auto& getStorage() const noexcept
    {
      return std::get<ComponentStorage<Component>>(m_storage);
    }

    template <typename TComponent, typename TSelf>
    static auto* componentImpl(TSelf& self, core::EntityId id)
    {
      static_assert(
          loc_contains_v<TComponent, TComponents...>,
          "Archetype::component<T>: Type T is not part of this Archetype definition.");
      if (auto it = self.m_entities.find(id); it != self.m_entities.end())
      {
        const auto index = it->second;
        return &(self.template getStorage<TComponent>()[index]);
      }
      return static_cast<decltype(&(self.template getStorage<TComponent>()[0]))>(nullptr);
    }
  };
}