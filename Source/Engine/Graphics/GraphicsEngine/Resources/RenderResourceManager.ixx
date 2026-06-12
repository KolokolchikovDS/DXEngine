module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.RenderResourceManager;

import Engine.Graphics.Utils;
export import Engine.Graphics.BufferManager;
import Engine.Graphics.Sampler;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Core.GpuProfiler;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Color;
import Engine.Foundation.CpuProfiler;


namespace gfx
{
  export class CRenderResourceManager
  {
  public:
    explicit CRenderResourceManager(nvrhi::DeviceHandle);

    void beginFrame(size_t frameIndex) noexcept { m_frameIndex = frameIndex; }
    void updateResources(const core::SceneRenderInfo&, const nvrhi::FramebufferInfoEx&);

    void allocateFont(core::GpuFontData font);
    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo);

    nvrhi::BufferHandle bufferHandle(EBufferInstance resource) const;
    nvrhi::TextureHandle getTexture(EBufferInstance resource) const;
    nvrhi::SamplerHandle getSampler(ESampler) const;
    
    const MeshRenderItem& meshletRenderItem(core::CGpuMeshId id) const;

  private:
    void updateLocalInstancedBatches(const core::SceneRenderInfo&);

    nvrhi::DeviceHandle m_device;
    size_t m_frameIndex = 0;

    CBufferManager m_bufferManager;
    CSamplerCache m_samplers;

    FVector<InstancedBatch> m_instancedBatchesLocal;
    FHashFlatMap<core::CGpuMeshId, MeshRenderItem> m_meshletRenderItems;
  };
}