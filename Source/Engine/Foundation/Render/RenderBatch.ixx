export module Engine.Foundation.Render.Batch;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.GpuMeshId;

namespace core
{
  export struct RenderBatch
  {
    CGpuMeshId  meshId; 
    uint32 firstInstance;  
    uint32 instanceCount;
  };
}