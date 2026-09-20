// RtDi.hlsl — the engine's RTXDI ReSTIR DI pass: one dispatch per frame that gives a pixel its own
// light sample, resamples it against what its neighbours carried in, and shades it.
//
// The kernel is built the way the SDK's minimal sample builds its fused one: the initial sampling of
// the pixel, then one call into the fused spatio-temporal resampling, then the shading of the light the
// reservoir settled on, then the store. Everything that is about this engine - the G-buffer, the
// material evaluation, the light buffer, the rays - sits behind the RtxdiBridge headers; everything
// that is about ReSTIR DI comes from the SDK's Rtxdi/DI headers below.
//
// The output is direct lighting only: the sun and the local lights. The sky and the image based
// lighting stay with the engine's own passes, which is also why the sky is not a light of the light
// buffer.

#include "RtxdiBridge/RtxdiApplicationBridge.hlsli"

#include "Rtxdi/DI/InitialSampling.hlsli"
#include "Rtxdi/DI/ReservoirStorage.hlsli"
#include "Rtxdi/DI/SpatioTemporalResampling.hlsli"

[numthreads(RTXDI_SCREEN_SPACE_GROUP_SIZE, RTXDI_SCREEN_SPACE_GROUP_SIZE, 1)]
void CS(uint2 pixelPosition : SV_DispatchThreadID)
{
  if (any(pixelPosition >= uint2(g_frameData.resolution)))
    return;

  const RtxdiConstants constants = g_rtxdiConstants;

  // The surface of this pixel, decoded with the material evaluation the deferred shading pass runs: the
  // resampling weighs its light samples against it, and the shading lights it.
  const RAB_Surface surface = RAB_GetGBufferSurface(int2(pixelPosition), false);

  RTXDI_DIReservoir reservoir = RTXDI_EmptyDIReservoir();
  float3 directLighting = float3(0.0f, 0.0f, 0.0f);

  if (RAB_IsSurfaceValid(surface))
  {
    // The SDK separates the random sequences of its passes by the seed they are initialised with, and
    // this kernel runs two of them: the initial sampling and the resampling.
    RTXDI_RandomSamplerState rng = RTXDI_InitRandomSampler(pixelPosition, constants.runtimeParams.frameIndex, RTXDI_DI_GENERATE_INITIAL_SAMPLES_RANDOM_SEED);

    // The pixel's own light, drawn from the local lights and the sun and combined by the SDK. The
    // environment stream has nothing to draw from (the sky is not in the light buffer), and the BRDF
    // stream finds no light (the lights are analytic and not in the scene), so the host keeps the
    // sample count of both at zero - RtxdiShaderParams.hlsli spells that out along with the rest of
    // what the host side has to hold to.
    RAB_LightSample lightSample = RAB_EmptyLightSample();
    reservoir = RTXDI_SampleLightsForSurface(rng, rng, surface, constants.initialSamplingParams, constants.lightBufferParams, lightSample);

    if (constants.enableResampling != 0)
    {
      // What the pixel carried in from the previous frame is resampled against its temporal and spatial
      // neighbours here, and the light sample is handed back for the reservoir that comes out of it.
      int2 temporalSamplePixelPos = int2(-1, -1);
      reservoir = RTXDI_DISpatioTemporalResampling(pixelPosition, surface, reservoir, rng, RAB_GetScreenSpaceMotion(int2(pixelPosition)),
                                                   constants.inputBufferIndex, constants.runtimeParams, constants.restirDIReservoirBufferParams,
                                                   constants.spatioTemporalResamplingParams, temporalSamplePixelPos, lightSample);
    }

    if (RTXDI_IsValidDIReservoir(reservoir))
    {
      // A reservoir holds the light's index and the random numbers that sampled it, so the sample is
      // rebuilt here: it is the same sample the resampling weighed, whichever pixel and frame it came
      // from, and rebuilding it is what keeps the shading and the weights in agreement.
      const RAB_LightSample selectedSample = RAB_SamplePolymorphicLight(
          RAB_LoadLightInfo(RTXDI_GetDIReservoirLightIndex(reservoir), false), surface, RTXDI_GetDIReservoirSampleUV(reservoir));

      directLighting = RAB_ShadeSurfaceWithLightSample(selectedSample, surface) * RTXDI_GetDIReservoirInvPdf(reservoir);

      // The light that won the resampling has to reach this surface: an invisible one leaves the pixel
      // dark, and the visibility bit it just failed is what the next frame reuses.
      if (!RAB_GetConservativeVisibility(surface, selectedSample))
      {
        directLighting = float3(0.0f, 0.0f, 0.0f);
        RTXDI_StoreVisibilityInDIReservoir(reservoir, float3(0.0f, 0.0f, 0.0f), true);
      }
    }
  }

  g_rtxdiLighting[pixelPosition] = float4(directLighting, 1.0f);

  // The reservoir goes back for the next frame, an empty one on a sky pixel - which is what the
  // resampling expects to find when it reprojects a neighbour onto one.
  RTXDI_StoreDIReservoir(reservoir, constants.restirDIReservoirBufferParams, pixelPosition, constants.outputBufferIndex);
}
