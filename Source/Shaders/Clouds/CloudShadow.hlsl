#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// The shadow of a cloud is the light the layer takes out of the sun on its way to the ground, so the
// march only needs the medium - not the sky around it.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>
#include <Include/Clouds.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture3D<float4> g_cloudNoiseShape : register(t0);
Texture3D<float4> g_cloudNoiseDetail : register(t1);
Texture2D<float4> g_cloudWeatherMap : register(t2);
SamplerState g_linearWrapSampler : register(s0);
RWTexture2D<float> g_cloudShadowMap : register(u0);

// One texel of the cloud shadow map: the transmittance the sun light has on its way down to the
// ground of this texel's world position. The walk starts where the light enters the layer, so the
// steps are spent inside it, and it stops early once nothing can get through any more.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_cloudShadowMap.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  // Debug views and the night look: no shadow, like the clouds themselves. So is a frame in which
  // the shading was told to ignore the layer's shadow.
  if (g_frameData.renderMode != RENDER_MODE_LIT || g_frameData.cloudShadowsEnabled == 0)
  {
    g_cloudShadowMap[dispatchThreadId.xy] = 1.0f;
    return;
  }

  const float2 uv    = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);
  const float2 worldXZ = float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ) +
                         (uv - 0.5f) * g_frameData.cloudShadowExtent;
  const float3 planetPosition = worldToPlanetPosition(float3(worldXZ.x, 0.0f, worldXZ.y));
  const float3 sunDirection   = normalize(-g_frameData.sun.directionAndIntensity.xyz);

  // Where the light enters the layer: the ground sits below it, so the ray leaves the bottom shell
  // at its far root.
  float entryNear = 0.0f;
  float entryFar  = 0.0f;
  if (!raySphereInterval(planetPosition,
                         sunDirection,
                         float3(0.0f, 0.0f, 0.0f),
                         ATMOSPHERE_BOTTOM_RADIUS_KM + CLOUDS_LAYER_BOTTOM_KM,
                         entryNear,
                         entryFar) ||
      entryFar <= 0.0f)
  {
    // The light never reaches the layer above this spot (the planet is in the way): nothing to take
    // out of it.
    g_cloudShadowMap[dispatchThreadId.xy] = 1.0f;
    return;
  }

  const float3 layerEntry = planetPosition + sunDirection * entryFar;
  const CloudColumn column = cloudColumn(planetToWorldPosition(layerEntry), g_cloudWeatherMap, g_linearWrapSampler);
  const float3 transmittance = cloudSunTransmittance(column,
                                                     layerEntry,
                                                     sunDirection,
                                                     g_cloudNoiseShape,
                                                     g_cloudNoiseDetail,
                                                     g_linearWrapSampler,
                                                     CLOUDS_SHADOW_SAMPLES);

  // The medium of a cloud is grey, so any channel of the transmittance is the one a shadow wants.
  g_cloudShadowMap[dispatchThreadId.xy] = transmittance.r;
}
