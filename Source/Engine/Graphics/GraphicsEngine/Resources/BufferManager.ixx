module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.BufferManager;

import Engine.Graphics.Buffer;
import Engine.Graphics.Rtxdi;
import Engine.Graphics.Ddgi;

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
    // The resampling constants, rewritten once per frame of the ray traced path.
    RtxdiConstants,
    RtxdiLightData,
    RtxdiLightIndexMapping,
    RtxdiNeighborOffsets,
    RtxdiRisBuffer,
    RtxdiDiReservoirs,

    // The DDGI probe volume: the root constants of its passes, one block per frame in flight like the
    // frame data, and the packed volume description the shaders unpack. Both are created from
    // CDdgiManager once the volume is sized.
    DdgiConstants,
    DdgiVolumes,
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

    // Writes CPU data into one frame copy of a buffer: the passes that fill their own inputs (the light
    // buffer, the resampling constants) write through this.
    void updateData(nvrhi::CommandListHandle cmdList, EBufferInstance buffer, size_t frameIndex, const void* data, size_t count) const
    {
      auto& bufferInstance = m_buffers.at(buffer);
      const auto index     = bufferInstance.handleCount() == 1 ? 0 : frameIndex;
      bufferInstance.updateData(cmdList, index, data, count);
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

    // The DDGI volume's buffers. Like the RTXDI set, they follow a manager rather than a frame: the
    // volume is sized once and the description is refreshed as the grid follows the camera.
    void refreshDdgi(const CDdgiManager& ddgi);

  private:
    nvrhi::DeviceHandle m_device;
    // Mutable because the write helper below mutates through it from const callers (the passes hold
    // their resource manager by const reference); the handles it resolves stay the same either way.
    mutable FHashFlatMap<EBufferInstance, CBuffer> m_buffers;
  };
}