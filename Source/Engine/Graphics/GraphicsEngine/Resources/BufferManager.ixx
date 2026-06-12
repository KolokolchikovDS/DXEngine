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

  export class CBufferManager
  {
  public:
    explicit CBufferManager(nvrhi::DeviceHandle);

    const CBuffer& buffer(EBufferInstance buffer) const { return m_bufferInstances.at(buffer); }
    CBuffer& buffer(EBufferInstance buffer) { return m_bufferInstances.at(buffer); }

    nvrhi::BufferHandle bufferHandle(EBufferInstance, size_t frameIndex) const;

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<EBufferInstance, CBuffer> m_bufferInstances;
  };
}