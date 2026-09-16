#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// The bake only looks the sky table up, so it does not need the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>
#include <Include/Environment.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float4> g_atmosphereSkyView : register(t1);
SamplerState g_linearClampSampler : register(s0);

RWTexture2DArray<float4> g_environmentBase : register(u0);
RWTexture2DArray<float4> g_environmentRadiance : register(u1);

// The environment is the sky itself: the same tables the background pass samples, evaluated per
// cube texel. The sky-view table already holds every scattering order, and the sun disk and the
// planet's ground are added here because the table resolves neither.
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

  // Below the horizon the environment is the planet's ground, which reflects the sky it sees:
  // the mirrored direction is what a diffuse surface under a uniform sky returns.
  const float3 skyDirection = direction.y >= 0.0f ? direction : float3(direction.x, -direction.y, direction.z);

  const float2 skyViewUv = skyViewLutUv(atmosphere, planetPosition, skyDirection, sunDirection);
  float3 radiance = g_atmosphereSkyView.SampleLevel(g_linearClampSampler, skyViewUv, 0.0f).rgb * illuminance;

  // The disk is composited after the table lookup in the background pass and has to be added
  // here too, or mirrors would reflect a sunless sky.
  radiance += sunDiskLuminance(atmosphere, planetPosition, direction, sunDirection, illuminance, g_atmosphereTransmittance, g_linearClampSampler);

  if (direction.y < 0.0f)
  {
    const float viewHeight = length(planetPosition);
    const float3 transmittanceToSun = sampleTransmittanceLut(g_atmosphereTransmittance, g_linearClampSampler, atmosphere, viewHeight, sunDirection.y);
    const float groundSunAmount     = saturate(sunDirection.y);

    radiance *= atmosphere.groundAlbedo;
    radiance += atmosphere.groundAlbedo / c_atmospherePi * illuminance * groundSunAmount * transmittanceToSun;
  }

  g_environmentBase[dtid] = float4(radiance, 1.0f);
  g_environmentRadiance[dtid] = float4(radiance, 1.0f);
}
