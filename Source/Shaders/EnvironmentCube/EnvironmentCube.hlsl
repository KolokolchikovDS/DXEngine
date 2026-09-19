#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Atmosphere.hlsli>
#include <Include/Clouds.hlsli>
#include <Include/CloudsMarch.hlsli>
#include <Include/Environment.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

// The bake reads the multiple scattering table too: the clouds of a cube texel gather the same
// ambient light the clouds of the frame do (see the cloud march).
Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float4> g_atmosphereSkyView : register(t2);
Texture3D<float4> g_cloudNoiseShape : register(t3);
Texture3D<float4> g_cloudNoiseDetail : register(t4);
Texture2D<float4> g_cloudWeatherMap : register(t5);
SamplerState g_linearClampSampler : register(s0);
SamplerState g_linearWrapSampler : register(s1);

RWTexture2DArray<float4> g_environmentBase : register(u0);
RWTexture2DArray<float4> g_environmentRadiance : register(u1);

// The environment is the sky itself: the same tables the background pass samples, evaluated per
// cube texel, plus the cloud layer the background marches every frame - a bake that walked only the
// clear atmosphere would leave the clouds out of every reflection. The sky-view table already holds
// every scattering order and the lit ground below the horizon. The base cube stays sunless on
// purpose (see below); only the sharp mirror level gets the sun disk composited in.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width = 0;
  uint height = 0;
  uint faces = 0;
  g_environmentBase.GetDimensions(width, height, faces);
  if (dtid.x >= width || dtid.y >= height || dtid.z >= faces)
    return;

  const AtmosphereParameters atmosphere = atmosphereParameters();
  const float2 faceUv = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float3 direction = cubeFaceDirection(dtid.z, faceUv);

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 planetPosition = worldToPlanetPosition(cameraPosition);
  const float3 sunDirection   = sunDirectionFromFrame(g_frameData);
  const float illuminance     = SUN_INTENSITY * ATMOSPHERE_SKY_INTENSITY;

  const float2 skyViewUv = skyViewLutUv(atmosphere, planetPosition, direction, sunDirection);
  const float3 skyRadiance = g_atmosphereSkyView.SampleLevel(g_linearClampSampler, skyViewUv, 0.0f).rgb * illuminance;

  // The same composite the background pass makes, on the same terms: the layer takes what it covers
  // out of the sky and adds what it scatters back. The bake has no history to blend against, so the
  // march starts dead centre in its first step instead of dithering.
  const CloudResources resources = {g_cloudNoiseShape, g_cloudNoiseDetail, g_cloudWeatherMap,
                                    g_atmosphereTransmittance, g_linearWrapSampler, g_linearClampSampler};
  float layerMidDistance = 0.0f;
  const float4 clouds = cloudRayMarch(resources,
                                      planetPosition,
                                      direction,
                                      sunDirection,
                                      atmosphere,
                                      1e6f,
                                      CLOUDS_BAKE_STEPS,
                                      CLOUDS_BAKE_LIGHT_STEPS,
                                      0.5f,
                                      layerMidDistance);

  const float3 cloudySky = skyRadiance * clouds.a + clouds.rgb;

  // The base cube feeds the 128-tap GGX prefilter and the coarse irradiance integration, neither
  // of which can resolve the ~1e5x brighter sun disk: rare hits would bake sparse fireflies into
  // every rough mip. So the base stays sunless; the punctual sun path lights those lobes instead.
  g_environmentBase[dtid] = float4(cloudySky, 1.0f);

  // The disk is composited after the table lookup in the background pass and has to be added
  // to the sharp mirror level too, or mirrors would reflect a sunless sky. A cloud in front of it
  // takes it away, the way the background's own composite does.
  const float3 sunDisk = sunDiskLuminance(atmosphere, planetPosition, direction, sunDirection, illuminance, g_atmosphereTransmittance, g_linearClampSampler);
  g_environmentRadiance[dtid] = float4(cloudySky + sunDisk * clouds.a, 1.0f);
}
