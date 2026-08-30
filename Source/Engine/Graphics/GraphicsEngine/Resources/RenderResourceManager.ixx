module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <compare>
export module Engine.Graphics.RenderResourceManager;

import Engine.Graphics.Utils;
export import Engine.Graphics.BufferManager;
export import Engine.Graphics.TextureManager;
export import Engine.Graphics.Sampler;
import Engine.Graphics.BindlessTextureArray;
import Engine.Graphics.Core.Types;
import Engine.Graphics.RHI.DX12.MemoryInfo;
import Engine.Graphics.RHI.DX12.GpuProfiler;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.FormatUtils;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.GpuTextureId;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Color;
import Engine.Foundation.CpuProfiler;


namespace gfx
{
  export struct GpuCounters
  {
    uint32 visibleInstances  = 0;
    uint32 meshletCandidates = 0;
    uint32 visibleMeshlets   = 0;
    uint32 triangles         = 0;
  };

  export struct LightingDebugData
  {
    uint32 ndotlSum = 0;
    uint32 ndothSum = 0;
    uint32 specSum  = 0;
    uint32 ndotySum = 0;
    uint32 count    = 0;
    uint32 hist0    = 0;
    uint32 hist1    = 0;
    uint32 hist2    = 0;
    uint32 hist3    = 0;
    uint32 ndotxSum = 0;
    uint32 ndotzSum = 0;
  };

  export class CRenderResourceManager
  {
  public:
    explicit CRenderResourceManager(nvrhi::DeviceHandle, const dx12::CD3D12FrameManager&);

    void beginFrame(size_t frameIndex) noexcept
    {
      m_frameIndex = frameIndex;
      ++m_frameCount;
    }
    void updateResources(const core::SceneRenderInfo&, const nvrhi::FramebufferInfoEx&);

    void allocateFont(core::GpuFontData font);
    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo);
    core::CGpuTextureId allocateTexture(const core::DecodedTextureData& texture);
    int32 allocateMaterial(const GpuMaterialData& material);


    nvrhi::BufferHandle bufferHandle(EBufferInstance resource) const;
    nvrhi::TextureHandle textureHandle(ETextureInstance resource) const;
    nvrhi::TextureHandle textureHandle(core::CGpuTextureId id) const;
    nvrhi::SamplerHandle samplerHandle(ESamplerInstance) const;

    uint32 textureDescriptorIndex(core::CGpuTextureId id) const;
    nvrhi::BindingLayoutHandle bindlessTextureLayout() const;
    nvrhi::DescriptorTableHandle bindlessTextureTable() const;
    
    const MeshRenderItem& meshletRenderItem(core::CGpuMeshId id) const;

    size_t bufferMemoryBytes() const { return m_bufferManager.totalMemoryBytes(); }
    size_t transientBufferMemoryBytes() const { return m_bufferManager.transientMemoryBytes(); }
    size_t geometryBufferMemoryBytes() const { return m_bufferManager.geometryMemoryBytes(); }
    size_t renderTargetMemoryBytes() const { return m_textureManager.totalMemoryBytes(); }

    size_t textureMemoryBytes() const
    {
      size_t total = 0;
      for (const auto& [_, handle] : m_textures)
        if (handle)
          total += gfx::textureMemoryBytes(handle->getDesc());
      return total;
    }

    size_t meshCount() const { return m_meshletRenderItems.size(); }
    size_t materialCount() const { return m_bufferManager.buffer(EBufferInstance::Materials).count(); }
    size_t textureCount() const { return m_textures.size(); }

    dx12::GpuMemoryInfo gpuMemoryInfo() const;

    nvrhi::BufferHandle countersReadbackBuffer(size_t frameIndex) const
    {
      return m_countersReadback[frameIndex % core::c_numFlyFrames];
    }

    nvrhi::BufferHandle lightingDebugReadbackBuffer(size_t frameIndex) const
    {
      return m_lightingDebugReadback[frameIndex % core::c_numFlyFrames];
    }

    const GpuCounters& gpuCounters() const { return m_gpuCounters; }
    bool gpuCountersValid() const { return m_gpuCountersValid; }

    const LightingDebugData& lightingDebug() const { return m_lightingDebug; }
    bool lightingDebugValid() const { return m_lightingDebugValid; }

  private:
    void updateLocalInstancedBatches(const core::SceneRenderInfo&);

    nvrhi::DeviceHandle m_device;
    size_t m_frameIndex = 0;
    size_t m_frameCount = 0;

    CBufferManager m_bufferManager;
    CTextureManager m_textureManager;
    CSamplerCache m_samplers;

    FVector<InstancedBatch> m_instancedBatchesLocal;
    uint32 m_maxVisibleMeshlets = 0;
    FHashFlatMap<core::CGpuMeshId, MeshRenderItem> m_meshletRenderItems;
    FHashFlatMap<core::CGpuTextureId, nvrhi::TextureHandle> m_textures;
    FHashFlatMap<core::CGpuTextureId, uint32> m_textureIndices;
    CBindlessTextureArray m_bindlessTextures;

    FVector<nvrhi::BufferHandle> m_countersReadback;
    GpuCounters m_gpuCounters{};
    bool m_gpuCountersValid = false;

    FVector<nvrhi::BufferHandle> m_lightingDebugReadback;
    LightingDebugData m_lightingDebug{};
    bool m_lightingDebugValid = false;
  };
}