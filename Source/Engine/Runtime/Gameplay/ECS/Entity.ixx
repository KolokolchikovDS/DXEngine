export module Engine.Runtime.Gameplay.Ecs.Entity;

import <atomic>;


export namespace ecs
{
  using EntityId = int;

  inline EntityId nextEntityId()
  {
    static std::atomic<EntityId> id = 100;
    return id.fetch_add(1, std::memory_order_relaxed);
  }

}