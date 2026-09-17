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
// cube texel. The sky-view table already holds every scattering order and the lit ground below
// the horizon. The base cube stays sunless on purpose (see below); only the sharp mirror level
// gets the sun disk composited in, because no table resolves it.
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

  // The base cube feeds the 128-tap GGX prefilter and the coarse irradiance integration, neither
  // of which can resolve the ~1e5x brighter sun disk: rare hits would bake sparse fireflies into
  // every rough mip. So the base stays sunless; the punctual sun path lights those lobes instead.
  g_environmentBase[dtid] = float4(skyRadiance, 1.0f);

  // The disk is composited after the table lookup in the background pass and has to be added to the
  // sharp mirror level too, or mirrors would reflect a sunless sky. Widened: a disk three texels across
  // on a 512 px face leaves every near mirror surface with a hard, blocky reflection of the sun, while
  // the glow spreads it over a few degrees at the same energy. The sharp glint stays with the analytic
  // sun highlight. It vanishes below the horizon on its own.
  const float3 sunDisk = sunDiskLuminance(
      atmosphere, planetPosition, direction, sunDirection, illuminance, g_atmosphereTransmittance, g_linearClampSampler,
      ENVIRONMENT_SUN_GLOW_WIDEN);
  g_environmentRadiance[dtid] = float4(skyRadiance + sunDisk, 1.0f);
}
