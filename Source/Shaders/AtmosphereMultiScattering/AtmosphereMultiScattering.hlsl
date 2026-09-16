#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// This shader builds the multiple scattering table, so it marches without it (see the header).
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

Texture2D<float4> g_atmosphereTransmittance : register(t0);
SamplerState g_linearClampSampler : register(s0);
RWTexture2D<float4> g_atmosphereMultiScattering : register(u0);

// Multiple scattering table: the light that scattered more than once, stored per (sun zenith
// cosine, altitude). Following the paper, the second scattering order is integrated over the
// sphere of directions with an isotropic phase function and then summed as a geometric series,
// which approximates every higher order at once - so the table only ever needs this one build
// per sun direction instead of an iteration per scattering order.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_atmosphereMultiScattering.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  const AtmosphereParameters atmosphere = atmosphereParameters();

  // A sub texel offset keeps bilinear sampling of the table exact.
  const float2 texelUv = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);
  const float2 uv = float2(fromSubUvsToUnit(texelUv.x, width), fromSubUvsToUnit(texelUv.y, height));

  // The table is symmetric around the vertical axis, so the sun only needs its zenith angle:
  // the build places it in the X-Y plane and every ground point sees it under the same angle.
  const float sunZenithCosAngle = uv.x * 2.0f - 1.0f;
  const float3 sunDirection     = float3(sqrt(saturate(1.0f - sunZenithCosAngle * sunZenithCosAngle)), sunZenithCosAngle, 0.0f);

  const float altitudeRange  = atmosphere.topRadius - atmosphere.bottomRadius - ATMOSPHERE_PLANET_RADIUS_OFFSET_KM;
  const float planetHeight   = atmosphere.bottomRadius + saturate(uv.y + ATMOSPHERE_PLANET_RADIUS_OFFSET_KM) * altitudeRange;
  const float3 planetPosition = float3(0.0f, planetHeight, 0.0f);

  const uint directionCount    = ATMOSPHERE_MULTI_SCATTERING_SQRT_DIRECTIONS;
  const float directionWeight  = 4.0f * c_atmospherePi / float(directionCount * directionCount);

  float3 accumulatedLuminance            = 0.0f;
  float3 accumulatedMultiScatteringAsOne = 0.0f;
  for (uint azimuthStep = 0; azimuthStep < directionCount; ++azimuthStep)
  {
    for (uint elevationStep = 0; elevationStep < directionCount; ++elevationStep)
    {
      // Uniform distribution of directions over the sphere, poles along the vertical axis.
      const float azimuth      = 2.0f * c_atmospherePi * (float(azimuthStep) + 0.5f) / float(directionCount);
      const float elevationCos = 1.0f - 2.0f * (float(elevationStep) + 0.5f) / float(directionCount);
      const float elevationSin = sqrt(saturate(1.0f - elevationCos * elevationCos));
      const float3 rayDirection = float3(elevationSin * cos(azimuth), elevationCos, elevationSin * sin(azimuth));

      const SingleScatteringResult sample = integrateScatteredLuminance(planetPosition,
                                                                        rayDirection,
                                                                        sunDirection,
                                                                        atmosphere,
                                                                        true,
                                                                        false,
                                                                        false,
                                                                        ATMOSPHERE_MULTI_SCATTERING_SAMPLES,
                                                                        ATMOSPHERE_MAX_DISTANCE_KM,
                                                                        g_atmosphereTransmittance,
                                                                        g_linearClampSampler);

      accumulatedLuminance += sample.luminance * directionWeight;
      accumulatedMultiScatteringAsOne += sample.multiScatteringAsOne * directionWeight;
    }
  }

  const float3 multiScatteringAsOne  = accumulatedMultiScatteringAsOne * isotropicPhase();
  const float3 secondOrderLuminance  = accumulatedLuminance * isotropicPhase();

  // Sum of the geometric series 1 + r + r^2 + ... = 1 / (1 - r) over the scattering orders.
  const float3 seriesRatio = min(multiScatteringAsOne, ATMOSPHERE_MULTI_SCATTERING_SERIES_CLAMP);
  const float3 seriesSum   = 1.0f / (1.0f - seriesRatio);

  g_atmosphereMultiScattering[dispatchThreadId.xy] = float4(secondOrderLuminance * seriesSum * ATMOSPHERE_MULTI_SCATTERING_SCALE, 1.0f);
}
