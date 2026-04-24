module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.MeshletBuffer;

import Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;
import Engine.Graphics.Core.GpuProfiler;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshTypes;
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
        m_vertexPositionsBuffer{device, "Meshlet Vertex Positions", c_initialVerticesCapacity},
        m_vertexAttributesBuffer{device, "Meshlet Vertex Attributes", c_initialVerticesCapacity},
        m_meshletsBuffer{device, "Meshlets Buffer", c_initialMeshletsCapacity},
        m_meshletBoundsBuffer{device, "Meshlet Bounds Buffer", c_initialMeshletsCapacity},
        m_meshletCones{device, "Meshlet Cones", c_initialMeshletsCapacity},
        m_meshletVerticesBuffer{device, "Meshlet Vertices Buffer", c_initialMeshletVerticesCapacity},
        m_meshletTrianglesBuffer{device, "Meshlet Triangles Buffer", c_initialMeshletTrianglesCapacity},
        m_lodsBuffer{device, "Meshlet LODs Buffer", c_initialLodsCapacity}
    {
    }

    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo)
    {
      const auto globalVertexBase           = static_cast<uint32>(m_vertexPositionsBuffer.size());
      const auto globalMeshletVerticesBase  = static_cast<uint32>(m_meshletVerticesBuffer.size());
      const auto globalMeshletTrianglesBase = static_cast<uint32>(m_meshletTrianglesBuffer.size());
      const auto globalMeshletBase          = static_cast<uint32>(m_meshletsBuffer.size());
      const auto globalLodsBase             = static_cast<uint32>(m_lodsBuffer.size());
      
      for (auto& vertexIndex : meshletGeo.meshletVertexIndices)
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
        
        m_vertexPositionsBuffer.appendData(cmdList, meshletGeo.vertexPositions);
        m_vertexAttributesBuffer.appendData(cmdList, meshletGeo.vertexAttributes);
        m_meshletVerticesBuffer.appendData(cmdList, meshletGeo.meshletVertexIndices);
        m_meshletTrianglesBuffer.appendData(cmdList, meshletGeo.meshletTriangleIndices);
        m_meshletsBuffer.appendData(cmdList, meshletGeo.meshlets);
        m_meshletBoundsBuffer.appendData(cmdList, meshletGeo.meshletSpheres);
        m_meshletCones.appendData(cmdList, meshletGeo.meshletCones);
        m_lodsBuffer.appendData(cmdList, meshletGeo.lods);
      }

      cmdList->close();
      m_device->executeCommandList(cmdList);

      MeshRenderItem res;
      res.lodBufferOffset      = globalLodsBase;
      res.lodsCount       = static_cast<uint32>(meshletGeo.lods.size());
      res.lod0MeshletsCount = meshletGeo.lods.empty() ? 0 : meshletGeo.lods[0].meshletCount;
      res.meshBounds          = meshletGeo.meshBounds;

      auto key = core::CGpuMeshId{};
      m_meshletRenderItems.emplace(key, std::move(res));
      return key;
    }

    const MeshRenderItem& meshletRenderItem(core::CGpuMeshId id) const
    {
      if (auto it = m_meshletRenderItems.find(id); it != m_meshletRenderItems.end())
        return it->second;

      logError(__FUNCTION__, " Not found Mesh id ");
      BROKEN_INVARIANT(" Not found Mesh id ");
    }

    nvrhi::BufferHandle vertexPositionsBuffer() const { return m_vertexPositionsBuffer.gpuBuffer(); }
    nvrhi::BufferHandle vertexAttributesBuffer() const { return m_vertexAttributesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletsBuffer() const { return m_meshletsBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletBoundsBuffer() const { return m_meshletBoundsBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletCones() const { return m_meshletCones.gpuBuffer(); }
    nvrhi::BufferHandle meshletVerticesBuffer() const { return m_meshletVerticesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle meshletTrianglesBuffer() const { return m_meshletTrianglesBuffer.gpuBuffer(); }
    nvrhi::BufferHandle lodsBuffer() const { return m_lodsBuffer.gpuBuffer(); }

  private:
    nvrhi::DeviceHandle m_device;

    FHashFlatMap<core::CGpuMeshId, MeshRenderItem> m_meshletRenderItems;

    CDynamicStructuredBuffer<core::VertexPosition> m_vertexPositionsBuffer;
    CDynamicStructuredBuffer<core::VertexAttributes> m_vertexAttributesBuffer;
    CDynamicStructuredBuffer<core::Meshlet> m_meshletsBuffer;
    CDynamicStructuredBuffer<core::BoundingSphere> m_meshletBoundsBuffer;
    CDynamicStructuredBuffer<core::MeshletCone> m_meshletCones;
    CDynamicStructuredBuffer<uint32> m_meshletVerticesBuffer;
    CDynamicStructuredBuffer<uint32> m_meshletTrianglesBuffer;
    CDynamicStructuredBuffer<core::MeshLod> m_lodsBuffer;
  };
}