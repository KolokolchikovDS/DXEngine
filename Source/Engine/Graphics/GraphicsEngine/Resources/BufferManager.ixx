module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.BufferManager;

import Engine.Graphics.Buffer;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export enum class EBufferInstance
  {
    Undefined,

    InstanceTransforms,
    InstancesBatches,
    FrameData,


    MeshletVertexPositions,
    MeshletVertexAttributes,
    Meshlets,
    MeshletBounds,
    MeshletTriangles,
    MeshletLods,
    Materials,

    DebugLinesRenderQueue,

    GlyphVertices,
    GlyphTriangles,
    GlyphPrimitives,
    GlyphRenderItems,
    TextRenderQueue,
    TextGroupMap,

    // Transient
    FrameCounts,
    MeshletCandidates,
    VisibleInstanceMatrices,
    VisibleMeshlets,
    TransparentVisibleMeshlets,
    MeshletCullArgs,
    MeshletDrawArgs,

    // Persistent cross-frame visibility bitmasks (Prev/Curr, swapped each frame)
    MeshletVisibilityPrev,
    MeshletVisibilityCurr,
    InstanceVisibilityPrev,
    InstanceVisibilityCurr,
    // Occlusion hysteresis bits: a meshlet occluded once is still drawn (suspect);
    // it drops out only on the second consecutive occluded verdict.
    MeshletSuspectPrev,
    MeshletSuspectCurr,

    // Persistent hierarchical depth buffer (Prev/Curr, swapped each frame)
    HzbPrev,
    HzbCurr,
  };

  export class CBufferManager
  {
  public:
    explicit CBufferManager(nvrhi::DeviceHandle);

    const CBuffer& buffer(EBufferInstance buffer) const { return m_buffers.at(buffer); }
    CBuffer& buffer(EBufferInstance buffer) { return m_buffers.at(buffer); }

    size_t totalMemoryBytes() const;
    size_t transientMemoryBytes() const;
    size_t geometryMemoryBytes() const;

    nvrhi::BufferHandle handle(EBufferInstance buffer, size_t frameIndex) const
    {
      auto& bufferInstance = m_buffers.at(buffer);
      const auto index     = bufferInstance.handleCount() == 1 ? 0 : frameIndex;
      return bufferInstance.handle(index);
    }

    void swapTemporalVisibility()
    {
      m_buffers.at(EBufferInstance::MeshletVisibilityPrev).swapHandles(m_buffers.at(EBufferInstance::MeshletVisibilityCurr));
      m_buffers.at(EBufferInstance::InstanceVisibilityPrev).swapHandles(m_buffers.at(EBufferInstance::InstanceVisibilityCurr));
      m_buffers.at(EBufferInstance::MeshletSuspectPrev).swapHandles(m_buffers.at(EBufferInstance::MeshletSuspectCurr));
      m_buffers.at(EBufferInstance::HzbPrev).swapHandles(m_buffers.at(EBufferInstance::HzbCurr));
    }

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<EBufferInstance, CBuffer> m_buffers;
  };
}