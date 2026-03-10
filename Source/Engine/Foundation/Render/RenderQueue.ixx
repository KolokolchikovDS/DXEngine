export module Engine.Foundation.Render.Queue;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;

import Engine.Foundation.EntityId;

namespace core
{
  export class CRenderQueue
  {
  public:
    explicit CRenderQueue(size_t initCapacity)
    {
    }

  
  private:
    FVector<EntityId> m_entities;
    FVector<Matrix> m_matrices;
    FVector<SMeshletRenderItem> m_items; // TODO: change to item id.
  };
}