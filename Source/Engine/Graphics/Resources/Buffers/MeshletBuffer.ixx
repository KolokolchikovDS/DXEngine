module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphic.MeshletBuffer;

import Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  constexpr uint32 c_initialVerticesCapacity         = 1'048'576;
  constexpr uint32 c_initialMeshletsCapacity         = 262'144;
  constexpr uint32 c_initialMeshletVerticesCapacity  = 262'144;
  constexpr uint32 c_initialMeshletTrianglesCapacity = 262'144;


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

    core::SMeshletRenderItem allocateMesh(const core::SMeshletGeometry& meshletGeo)
    {
      core::SMeshletRenderItem res;
      res.verticesOffset         = m_verticesBuffer.appendData(meshletGeo.vertices);
      res.meshletCount           = meshletGeo.meshlets.size();
      res.meshletOffset          = m_meshletsBuffer.appendData(meshletGeo.meshlets);
      res.meshletVerticesOffset  = m_meshletVerticesBuffer.appendData(meshletGeo.meshletVertices);
      res.meshletTrianglesOffset = m_meshletTrianglesBuffer.appendData(meshletGeo.meshletTriangles);
      return res;
    }

    nvrhi::BufferHandle verticesBuffer() const { return m_verticesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletsBuffer() const { return m_meshletsBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletVerticesBuffer() const { return m_meshletVerticesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletTrianglesBuffer() const { return m_meshletTrianglesBuffer.gpuBuffer(); }

  private:
    nvrhi::DeviceHandle m_device;

    CDynamicStructuredBuffer<core::SVertex> m_verticesBuffer;
    CDynamicStructuredBuffer<core::SMeshlet> m_meshletsBuffer;
    CDynamicStructuredBuffer<uint32> m_meshletVerticesBuffer;
    CDynamicStructuredBuffer<uint32> m_meshletTrianglesBuffer;
  };
}