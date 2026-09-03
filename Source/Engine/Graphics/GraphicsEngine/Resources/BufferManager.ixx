module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.BufferManager;

import Engine.Graphics.Buffer;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.GpuMeshId;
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

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<EBufferInstance, CBuffer> m_buffers;
  };
}