export module Engine.Foundation.EntityIdGenerator;
import Engine.Foundation.EntityId;
import <atomic>;

namespace core
{
  class CEntityIdGenerator
  {
  public:
    CEntityIdGenerator() = default;

    EntityId nextId() noexcept { return m_lastId.fetch_add(1, std::memory_order_relaxed); }

  private:
    std::atomic<EntityId> m_lastId{c_startIdGeneration};
  };

  CEntityIdGenerator g_entityIdGenerator;
}


export EntityId generateEntityId() noexcept { return core::g_entityIdGenerator.nextId(); }