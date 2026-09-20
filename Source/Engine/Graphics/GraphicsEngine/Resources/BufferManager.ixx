module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.BufferManager;

import Engine.Graphics.Buffer;
import Engine.Graphics.Rtxdi;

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

    // Ray tracing geometry (LOD0 triangle lists): float32 vertices with the first UV channel and
    // 32 bit indices, both read by the acceleration structure builds.
    RtVertexData,
    RtIndexData,

    // Per instance data of the ray tracing scene (material and geometry offsets, indexed by the
    // instance id the structure carries): what a hit needs to alpha test and to look its triangles up.
    RtInstanceData,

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

    // XeGTAO parameters (small constant buffer, refreshed every frame).
    XegtaoConstants,

    // RTXDI resampling pipeline (ReSTIR DI): the light buffer the sampling passes read, the mapping
    // of light indices between frames, the spatial resampling offsets, the RIS buffer the
    // presampling writes, and the reservoirs the resampling passes ping pong through. Created from
    // CRtxdiManager at the moment it builds its sampling context, so their sizes follow the SDK.
    RtxdiLightData,
    RtxdiLightIndexMapping,
    RtxdiNeighborOffsets,
    RtxdiRisBuffer,
    RtxdiDiReservoirs,
  };

  // CPU mirror of XeGTAO GTAOConstants (External/XeGTAO/XeGTAO.h): 7 x 8-byte
  // vectors followed by 9 floats + 1 int, tightly packed on both sides
  // (HLSL rows: 6 x 16 bytes). Must stay 96 bytes to match the cbuffer.
  export struct XegtaoConstants
  {
    int32 viewportSize[2];
    float viewportPixelSize[2];
    float depthUnpackConsts[2];
    float cameraTanHalfFov[2];
    float ndcToViewMul[2];
    float ndcToViewAdd[2];
    float ndcToViewMulXPixelSize[2];
    float effectRadius;
    float effectFalloffRange;
    float radiusMultiplier;
    float padding0;
    float finalValuePower;
    float denoiseBlurBeta;
    float sampleDistributionPower;
    float thinOccluderCompensation;
    float depthMipSamplingOffset;
    int32 noiseIndex;
  };
  static_assert(sizeof(XegtaoConstants) == 96, "XegtaoConstants must stay 96 bytes to match the HLSL cbuffer layout");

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

    // (Re)creates the RTXDI resampling buffers for the sizes the sampling context reports. Called
    // whenever CRtxdiManager builds its context - the first time the ray traced path runs and again
    // after a render resize, because the reservoir layout follows the resolution.
    void refreshRtxdi(const CRtxdiManager& rtxdi);

  private:
    nvrhi::DeviceHandle m_device;
    FHashFlatMap<EBufferInstance, CBuffer> m_buffers;
  };
}