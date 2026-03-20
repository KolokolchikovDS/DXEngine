module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>

export module Engine.Graphics.MeshletBuffer;

import Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;
import Engine.Graphics.Core.GpuProfiler;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.GpuMeshId;
import Engine.Foundation.Logger;

namespace gfx
{
  constexpr uint32 c_initialVerticesCapacity         = 1'048'576;
  constexpr uint32 c_initialMeshletsCapacity         = 262'144;
  constexpr uint32 c_initialMeshletVerticesCapacity  = 262'144;
  constexpr uint32 c_initialMeshletTrianglesCapacity = 262'144;
  constexpr uint32 c_initialLodsCapacity             = 4096;


  export class CMeshletBuffer
  {
  public:
    explicit CMeshletBuffer(nvrhi::DeviceHandle device)
      : m_device(device),
        m_verticesBuffer{device, "Meshlet Vertex Buffer", c_initialVerticesCapacity},
        m_meshletsBuffer{device, "Meshlets Buffer", c_initialMeshletsCapacity},
        m_meshletBounds{device, "Meshlet Bounds Buffer", c_initialMeshletsCapacity},
        m_meshletVerticesBuffer{device, "Meshlet Vertices Buffer", c_initialMeshletVerticesCapacity},
        m_meshletTrianglesBuffer{device, "Meshlet Triangles Buffer", c_initialMeshletTrianglesCapacity},
        m_lodsBuffer{device, "Meshlet LODs Buffer", c_initialLodsCapacity}
    {
    }

    core::CGpuMeshId allocateMesh(core::SMeshletGeometry meshletGeo)
    {
      const auto globalVertexBase           = static_cast<uint32>(m_verticesBuffer.size());
      const auto globalMeshletVerticesBase  = static_cast<uint32>(m_meshletVerticesBuffer.size());
      const auto globalMeshletTrianglesBase = static_cast<uint32>(m_meshletTrianglesBuffer.size());
      const auto globalMeshletBase          = static_cast<uint32>(m_meshletsBuffer.size());
      const auto globalLodsBase             = static_cast<uint32>(m_lodsBuffer.size());

      for (auto& vertexIndex : meshletGeo.meshletVertices)
        vertexIndex += globalVertexBase;

      for (auto& meshlet : meshletGeo.meshlets)
      {
        meshlet.vertexOffset += globalMeshletVerticesBase;
        meshlet.triangleOffset += globalMeshletTrianglesBase;
      }

      for (auto& lod : meshletGeo.lods)
        lod.meshletOffset += globalMeshletBase;

      auto cmdList = m_device->createCommandList();
      cmdList->open();

      {
        ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

        m_verticesBuffer.appendData(cmdList, meshletGeo.vertices);
        m_meshletVerticesBuffer.appendData(cmdList, meshletGeo.meshletVertices);
        m_meshletsBuffer.appendData(cmdList, meshletGeo.meshlets);
        m_meshletBounds.appendData(cmdList, meshletGeo.meshletBounds);
        m_meshletTrianglesBuffer.appendData(cmdList, meshletGeo.meshletTriangles);
        m_lodsBuffer.appendData(cmdList, meshletGeo.lods);
      }

      cmdList->close();
      m_device->executeCommandList(cmdList);

      core::SMeshletRenderItem res;
      res.lodsOffset      = globalLodsBase;
      res.lodsCount       = static_cast<uint32>(meshletGeo.lods.size());
      res.maxMeshletCount = meshletGeo.lods.empty() ? 0 : meshletGeo.lods[0].meshletCount;
      res.meshBounds      = meshletGeo.meshBounds;

      auto key = core::CGpuMeshId{};
      m_meshletRenderItems.emplace(key, std::move(res));
      return key;
    }

    core::SMeshletRenderItem meshletRenderItem(core::CGpuMeshId id) const
    {
      if (auto it = m_meshletRenderItems.find(id); it != m_meshletRenderItems.end())
        return it->second;

      logError(__FUNCTION__, " Not found id ", id);
      return{};
    }

    nvrhi::BufferHandle verticesBuffer() const { return m_verticesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletsBuffer() const { return m_meshletsBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletBoundsBuffer() const { return m_meshletBounds.gpuBuffer(); }
    nvrhi::BufferHandle meshletVerticesBuffer() const { return m_meshletVerticesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletTrianglesBuffer() const { return m_meshletTrianglesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle lodsBuffer() const { return m_lodsBuffer.gpuBuffer(); }

  private:
    nvrhi::DeviceHandle m_device;

    FHashFlatMap<core::CGpuMeshId, core::SMeshletRenderItem> m_meshletRenderItems;

    CDynamicStructuredBuffer<core::SVertex> m_verticesBuffer;
    CDynamicStructuredBuffer<core::SMeshlet> m_meshletsBuffer;
    CDynamicStructuredBuffer<core::SBoundingSphere> m_meshletBounds;
    CDynamicStructuredBuffer<uint32> m_meshletVerticesBuffer;
    CDynamicStructuredBuffer<uint32> m_meshletTrianglesBuffer;
    CDynamicStructuredBuffer<core::SMeshLOD> m_lodsBuffer;
  };
}