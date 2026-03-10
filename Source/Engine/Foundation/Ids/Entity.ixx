export module Engine.Foundation.EntityId;

import <atomic>;


export namespace core
{
  using EntityId = int;

  inline EntityId nextEntityId()
  {
    static std::atomic<EntityId> id = 100;
    return id.fetch_add(1, std::memory_order_relaxed);
  }

}