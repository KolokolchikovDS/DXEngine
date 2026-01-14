module;
#include <nvrhi/nvrhi.h>
export module Engine.Runtime.Assets.MeshletBuffer;

import Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  constexpr uint32 c_initialVerticesCapacity         = 1'048'576;
  constexpr uint32 c_initialMeshletsCapacity         = 1'048'576;
  constexpr uint32 c_initialMeshletVerticesCapacity  = 1'048'576;
  constexpr uint32 c_initialMeshletTrianglesCapacity = 1'048'576;

  export class CMeshletBuffer
  {
  public:
    explicit CMeshletBuffer(nvrhi::DeviceHandle device)
      : m_device(device),
        m_verticesBuffer{device, "Meshlet Vertex Buffer", c_initialVerticesCapacity},
        m_meshletsBuffer{device, "Meshlets Buffer", c_initialMeshletsCapacity},
        m_meshletVerticesBuffer{device, "Meshlet Vertices Buffer", c_initialMeshletVerticesCapacity},
        m_meshletTrianglesBuffer{device, "Meshlet Triangles Buffer", c_initialMeshletTrianglesCapacity}
    {
    }

  private:
    nvrhi::DeviceHandle m_device;

    CDynamicStructuredBuffer<core::SVertex> m_verticesBuffer;
    CDynamicStructuredBuffer<core::SMeshlet> m_meshletsBuffer;
    CDynamicStructuredBuffer<uint32> m_meshletVerticesBuffer;
    CDynamicStructuredBuffer<uint32> m_meshletTrianglesBuffer;
  };
}