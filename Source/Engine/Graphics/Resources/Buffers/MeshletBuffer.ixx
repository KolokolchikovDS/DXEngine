module;
#include <nvrhi/nvrhi.h>
export module Engine.Runtime.Assets.MeshletBuffer;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  class CMeshletBuffer
  {
  public:
    explicit CMeshletBuffer(nvrhi::DeviceHandle device)
      : m_device(device)
    {
    }

  private:
    nvrhi::DeviceHandle m_device;

    nvrhi::BufferHandle m_vertexBuffer;
    nvrhi::BufferHandle m_meshletBuffer;
    nvrhi::BufferHandle m_meshletVerticesBuffer;
    nvrhi::BufferHandle m_meshletTrianglesBuffer;


    uint32 m_vertexBufferCount           = 0u;
    uint32 m_meshletBufferCount          = 0u;
    uint32 m_meshletVerticesBufferCount  = 0u;
    uint32 m_meshletTrianglesBufferCount = 0u;
  };
}