module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.Mesh;
export import :Data;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CMesh
  {
  public:
    nvrhi::BufferHandle vertexBuffer;
    nvrhi::BufferHandle indexBuffer;
    uint32 vertexCount = 0;
    uint32 indexCount  = 0;
    uint32 vertexStride = sizeof(SVertex);
    nvrhi::Format indexFormat = nvrhi::Format::R32_UINT;

    bool isIndexed() const { return indexBuffer && indexCount > 0; }
  };
}