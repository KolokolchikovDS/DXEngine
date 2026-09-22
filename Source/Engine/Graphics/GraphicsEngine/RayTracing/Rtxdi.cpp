module;
#include <cstdint>
#include <memory>
#include <algorithm>
#include <Shared/SharedRenderTypes.h>
#include <Rtxdi/DI/ReSTIRDI.h>
#include <Rtxdi/ImportanceSamplingContext.h>
#include <Rtxdi/LightSampling/RISBufferSegmentAllocator.h>
#include <Rtxdi/RtxdiUtils.h>
#include <Core/CheckMacros.h>

module Engine.Graphics.Rtxdi;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  namespace
  {
    // Spatial resampling draws its pixel offsets from a table this size, filled with
    // rtxdi::FillNeighborOffsetBuffer when the buffer is first used.
    constexpr uint32 c_neighborOffsetCount = 8192;

    // The light buffer is double buffered: the previous frame's copy stays readable for temporal
    // resampling, so every pool holds two copies of its lights.
    constexpr uint32 c_frameCopies = 2;

    // The environment (sky) enters the light buffer as a single light of its own pool.
    constexpr uint32 c_environmentLightCount = 1;
  }

  void CRtxdiManager::initialize(uint32 renderWidth, uint32 renderHeight, uint32 localLightCount, uint32 infiniteLightCount)
  {
    CHECK_MSG(renderWidth > 0 && renderHeight > 0, "RTXDI needs a render resolution");
    CHECK_MSG(localLightCount > 0, "RTXDI needs at least one local light in its light buffer");
    CHECK_MSG(infiniteLightCount > 0, "RTXDI needs the sun or the sky as an infinite light");

    m_renderWidth        = renderWidth;
    m_renderHeight       = renderHeight;
    m_localLightCount    = localLightCount;
    m_infiniteLightCount = infiniteLightCount;

    rtxdi::ImportanceSamplingContext_StaticParameters staticParameters;
    staticParameters.renderWidth  = renderWidth;
    staticParameters.renderHeight = renderHeight;
    staticParameters.NeighborOffsetCount = c_neighborOffsetCount;
    staticParameters.CheckerboardSamplingMode = rtxdi::CheckerboardMode::Off;
    staticParameters.regirStaticParams = {};

    m_context = std::make_unique<rtxdi::ImportanceSamplingContext>(staticParameters);

    // The pass that reads this context is fused: it samples the lights, resamples them and shades the
    // winner in one dispatch (see RtDi.hlsl), which is the SDK's own "fused spatiotemporal" pipeline.
    // The mode is not cosmetic - the SDK rotates its reservoir buffers along the pipeline it is told
    // about, and a fused pass left on the separated schedule reads a buffer that is two frames old
    // (and, on the first frames, one nothing has written).
    m_context->GetReSTIRDIContext().SetResamplingMode(rtxdi::ReSTIRDI_ResamplingMode::FusedSpatiotemporal);

    // The index ranges the SDK samples light from: local lights first, then the infinite ones (the
    // sun and the sky), then the environment light. The frame copies sit behind each other inside a
    // pool, and RAB_LoadLightInfo resolves the copy from the light index and the frame parity.
    RTXDI_LightBufferParameters lightBufferParameters{};
    lightBufferParameters.localLightBufferRegion    = { 0, localLightCount, 0, 0 };
    lightBufferParameters.infiniteLightBufferRegion = { localLightCount, infiniteLightCount, 0, 0 };
    lightBufferParameters.environmentLightParams    = { 1, localLightCount + infiniteLightCount, 0, 0 };
    m_context->SetLightBufferParams(lightBufferParameters);

    // The SDK's default initial sampling takes one local light and one infinite light per pixel and
    // weighs the streams as if it had taken ten MIS samples, which over-weights the local lights
    // against the sun. The fused resampling pass samples the light buffer itself, so it asks for its
    // own stream counts: several candidates for the RIS merge, one sun sample, and no environment
    // stream - the sky comes from the image based lighting, not from the light buffer.
    auto initialSamplingParams                      = m_context->GetReSTIRDIContext().GetInitialSamplingParameters();
    initialSamplingParams.numLocalLightSamples      = 8;
    initialSamplingParams.numInfiniteLightSamples   = 1;
    initialSamplingParams.numBrdfSamples            = 0;
    initialSamplingParams.numEnvironmentSamples     = 0;
    m_context->GetReSTIRDIContext().SetInitialSamplingParameters(initialSamplingParams);

    const uint32 lightsPerFrame = localLightCount + infiniteLightCount + c_environmentLightCount;
    m_sizes.lightBufferElementCount = lightsPerFrame * c_frameCopies;
    m_sizes.lightIndexMappingBytes  = static_cast<uint32>(sizeof(uint32) * m_sizes.lightBufferElementCount);
    m_sizes.neighborOffsetCount     = c_neighborOffsetCount;
    m_sizes.neighborOffsetBytes     = static_cast<uint32>(sizeof(uint16) * c_neighborOffsetCount);

    // The RIS buffer stores one uint2 per element; the light data buffer next to it caches the lights
    // of those elements so the initial sampling pass reads locally.
    const uint32 risElementCount = std::max(m_context->GetRISBufferSegmentAllocator().GetTotalSizeInElements(), 1u);
    m_sizes.risBufferBytes    = static_cast<uint32>(sizeof(uint32) * 2 * risElementCount);
    m_sizes.risLightDataBytes = static_cast<uint32>(sizeof(uint32) * 8 * risElementCount);

    // The reservoirs live in a block linear layout, so the size comes from the layout parameters and
    // not from the screen area.
    const auto reservoirParameters = m_context->GetReSTIRDIContext().GetReservoirBufferParameters();
    m_sizes.diReservoirBytes = static_cast<uint32>(sizeof(RTXDI_PackedDIReservoir)
                                                   * reservoirParameters.reservoirArrayPitch
                                                   * rtxdi::c_NumReSTIRDIReservoirBuffers);

    // The spatial resampling offsets: the SDK fills the table once as signed bytes and the shaders
    // read it as normalized float pairs.
    FVector<uint8> offsetBytes(static_cast<size_t>(m_sizes.neighborOffsetCount) * 2);
    rtxdi::FillNeighborOffsetBuffer(offsetBytes.data(), m_sizes.neighborOffsetCount);

    m_neighborOffsets.resize(offsetBytes.size());
    for (size_t index = 0; index < offsetBytes.size(); ++index)
    {
      const auto signedByte    = static_cast<int8>(offsetBytes[index]);
      m_neighborOffsets[index] = std::clamp(static_cast<float>(signedByte) / 127.0f, -1.0f, 1.0f);
    }

    // The local light PDF texture holds one pixel per light, laid out along a Z curve, and its full
    // mip chain is what the presampling pass descends.
    rtxdi::ComputePdfTextureSize(localLightCount,
                                 m_sizes.localLightPdfWidth,
                                 m_sizes.localLightPdfHeight,
                                 m_sizes.localLightPdfMipLevels);
  }

  void gfx::CRtxdiManager::setFrameIndex(uint32 frameIndex)
  {
    CHECK_MSG(valid(), "The RTXDI sampling context has to exist before its frame index moves");

    m_context->GetReSTIRDIContext().SetFrameIndex(frameIndex);
    // The SDK's SetFrameIndex refreshes the temporal resampling's permutation seed but not the fused
    // spatio-temporal one this pass runs with: without this round-trip the permutation pattern stays
    // at its initial value forever and consecutive frames resample the same permuted neighbours -
    // temporally correlated noise instead of the decorrelated one the SDK expects. The setter derives
    // the seed from the just-advanced frame index, so writing the parameters back is the refresh.
    auto& diContext             = m_context->GetReSTIRDIContext();
    const auto spatioTemporalParams = diContext.GetSpatioTemporalResamplingParameters();
    diContext.SetSpatioTemporalResamplingParameters(spatioTemporalParams);
  }

  gfx::RtxdiConstants gfx::CRtxdiManager::buildConstants(uint32 renderMode, bool resamplingEnabled) const
  {
    CHECK_MSG(valid(), "The RTXDI sampling context has to exist before its constants are built");

    const auto& diContext = m_context->GetReSTIRDIContext();

    RtxdiConstants constants{};
    constants.runtimeParams                     = diContext.GetRuntimeParams();
    constants.lightBufferParams                 = m_context->GetLightBufferParameters();
    constants.restirDIReservoirBufferParams     = diContext.GetReservoirBufferParameters();
    constants.initialSamplingParams             = diContext.GetInitialSamplingParameters();
    constants.spatioTemporalResamplingParams    = diContext.GetSpatioTemporalResamplingParameters();
    constants.enableResampling                  = resamplingEnabled ? 1u : 0u;
    constants.inputBufferIndex                  = diContext.GetBufferIndices().temporalResamplingInputBufferIndex;
    constants.outputBufferIndex                 = diContext.GetBufferIndices().initialSamplingOutputBufferIndex;

    // The render mode decides which of the two streams this frame samples, matching the lights the
    // uploader staged for it (see buildRtxdiLightData): the stream that is off draws no candidates, so
    // the resampling neither weighs nor shadows a light that the raster path has turned off.
    if (renderMode == RENDER_MODE_NIGHT)
      constants.initialSamplingParams.numInfiniteLightSamples = 0;
    else
      constants.initialSamplingParams.numLocalLightSamples = 0;

    return constants;
  }
}
