module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.MeshletBuffer;

import Engine.Graphics.Resources.Utils.DynamicBuffer;
import Engine.Graphics.Core.GpuProfiler;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.GpuMeshId;
import Engine.Foundation.Logger;


namespace gfx
{
  constexpr uint32 c_initialVerticesCapacity         = 1'048'576;
  constexpr uint32 c_initialMeshletsCapacity         = 262'144;
  constexpr uint32 c_initialMeshletTrianglesCapacity = 262'144;
  constexpr uint32 c_initialLodsCapacity             = 4096;

  export class CMeshletBuffer
  {
  public:
    explicit CMeshletBuffer(nvrhi::DeviceHandle device)
      : m_device(device),
        m_vertexPosBuffer{device, EBufferType::Raw, "Meshlet Vertexes", c_initialVerticesCapacity},
        m_vertexAttrBuffer{device, EBufferType::Raw, "Meshlet Vertexes", c_initialVerticesCapacity},
        m_meshletsBuffer{device, EBufferType::Structured, "Meshlets Buffer", c_initialMeshletsCapacity},
        m_meshletBoundsBuffer{device, EBufferType::Structured, "Meshlet Bounds Buffer", c_initialMeshletsCapacity},
        m_meshletTrianglesBuffer{device, EBufferType::Structured, "Meshlet Triangles Buffer", c_initialMeshletTrianglesCapacity},
        m_lodsBuffer{device, EBufferType::Structured, "Meshlet LODs Buffer", c_initialLodsCapacity}
    {
    }

    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo)
    {
      const auto globalVertexBase           = static_cast<uint32>(m_vertexPosBuffer.size());
      const auto globalMeshletTrianglesBase = static_cast<uint32>(m_meshletTrianglesBuffer.size());
      const auto globalMeshletBase          = static_cast<uint32>(m_meshletsBuffer.size());
      const auto globalLodsBase             = static_cast<uint32>(m_lodsBuffer.size());

      for (auto& meshlet : meshletGeo.meshlets)
      {
        meshlet.vertexOffset += globalVertexBase;
        meshlet.triangleOffset += globalMeshletTrianglesBase;
      }

      for (auto& lod : meshletGeo.lods)
      {
        lod.meshletOffset += globalMeshletBase;
      }

      auto cmdList = m_device->createCommandList();
      cmdList->open();

      {
        ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

        m_vertexPosBuffer.appendData(cmdList, meshletGeo.vertexPos);
        m_vertexAttrBuffer.appendData(cmdList, meshletGeo.vertexAttrs);
        m_meshletTrianglesBuffer.appendData(cmdList, meshletGeo.meshletTriangleIndices);
        m_meshletsBuffer.appendData(cmdList, meshletGeo.meshlets);
        m_meshletBoundsBuffer.appendData(cmdList, meshletGeo.meshletBounds);
        m_lodsBuffer.appendData(cmdList, meshletGeo.lods);
      }

      cmdList->close();
      m_device->executeCommandList(cmdList);

      MeshRenderItem res;
      res.lodBufferOffset   = globalLodsBase;
      res.lodsCount         = static_cast<uint32>(meshletGeo.lods.size());
      res.lod0MeshletsCount = meshletGeo.lods.empty() ? 0 : meshletGeo.lods[0].meshletCount;
      res.meshBounds        = meshletGeo.meshBounds;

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

    nvrhi::BufferHandle vertexPosBuffer() const { return m_vertexPosBuffer.gpuBuffer(0); }
    nvrhi::BufferHandle vertexAttrBuffer() const { return m_vertexAttrBuffer.gpuBuffer(0); }
    nvrhi::BufferHandle meshletsBuffer() const { return m_meshletsBuffer.gpuBuffer(0); }
    nvrhi::BufferHandle meshletBoundsBuffer() const { return m_meshletBoundsBuffer.gpuBuffer(0); }
    nvrhi::BufferHandle meshletTrianglesBuffer() const { return m_meshletTrianglesBuffer.gpuBuffer(0); }
    nvrhi::BufferHandle lodsBuffer() const { return m_lodsBuffer.gpuBuffer(0); }

  private:
    nvrhi::DeviceHandle m_device;

    FHashFlatMap<core::CGpuMeshId, MeshRenderItem> m_meshletRenderItems;

    CDynamicBuffer<VertexPos, 1> m_vertexPosBuffer;
    CDynamicBuffer<VertexAttr, 1> m_vertexAttrBuffer;
    CDynamicBuffer<Meshlet, 1> m_meshletsBuffer;
    CDynamicBuffer<MeshletBounds, 1> m_meshletBoundsBuffer;
    CDynamicBuffer<uint32, 1> m_meshletTrianglesBuffer;
    CDynamicBuffer<MeshLod, 1> m_lodsBuffer;
  };
}