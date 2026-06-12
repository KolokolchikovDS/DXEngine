module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.RenderResourceManager;

import Engine.Graphics.Utils;
import Engine.Graphics.Buffer;
import Engine.Graphics.Sampler;
import Engine.Graphics.Texture;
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
  export enum class EBufferInstance
  {
    Undefined,

    InstancesData,
    InstancesBatches,
    FrameData,

    
    MeshletVertexPositions,
    MeshletVertexAttributes,
    Meshlets,
    MeshletBounds,
    MeshletTriangles,
    MeshletLods,

    DebugLinesRenderQueue,

    GlyphVertices,
    GlyphTriangles,
    GlyphPrimitives,
    GlyphRenderItems,
    TextRenderQueue,

    // Transient
    FrameCounts,
    MeshletCandidates,
    VisibleMeshlets,
    MeshletCullArgs,
    MeshletDrawArgs,
  };

  

  export class CRenderResourceManager
  {
  public:
    explicit CRenderResourceManager(nvrhi::IDevice*);

    void beginFrame(size_t frameIndex) noexcept { m_frameIndex = frameIndex; }
    void updateResources(const core::SceneRenderInfo&, const nvrhi::FramebufferInfoEx&);

    void allocateFont(core::GpuFontData font);
    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo);

    nvrhi::BufferHandle getBuffer(EBufferInstance resource) const;
    nvrhi::TextureHandle getTexture(EBufferInstance resource) const;
    nvrhi::SamplerHandle getSampler(ESampler) const;
    
    const MeshRenderItem& meshletRenderItem(core::CGpuMeshId id) const;

  private:
    void updateLocalInstancedBatches(const core::SceneRenderInfo&);

    nvrhi::IDevice* m_device;
    size_t m_frameIndex = 0;

    FHashFlatMap<EBufferInstance, CBuffer> m_buffers;
    CSamplerCache m_samplers;

    FVector<InstancedBatch> m_instancedBatchesLocal;
    FHashFlatMap<core::CGpuMeshId, MeshRenderItem> m_meshletRenderItems;
  };
}