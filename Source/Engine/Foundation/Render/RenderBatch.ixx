export module Engine.Foundation.Render.Batch;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace core
{
  export struct RenderBatch
  {
    SMeshletRenderItem item; 
    uint32 firstInstance;  
    uint32 instanceCount;
  };
}