export module Engine.Runtime.Gameplay.RenderQueue;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;

import Engine.Runtime.Gameplay.Ecs.Entity;

namespace gameplay
{
  class CRenderQueue
  {
  public:
    explicit CRenderQueue(size_t initCapacity)
    {
    }

  
  private:
    FVector<ecs::EntityId> m_entities;
    FVector<Matrix> m_matrices;
    FVector<core::SMeshletRenderItem> m_items;
  };
}