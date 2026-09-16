#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_atmosphereTransmittance : register(t0);
SamplerState g_linearClampSampler : register(s0);
RWTexture3D<float4> g_atmosphereAerialPerspective : register(u0);

// Aerial perspective volume: for every froxel of the view frustum, the light the atmosphere
// scattered toward the camera up to that distance and the fraction of the scene light that
// survives it. One thread per froxel; the ray is cut at the froxel's own distance, so the near
// slices never pay for the whole march.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  uint depth  = 0;
  g_atmosphereAerialPerspective.GetDimensions(width, height, depth);
  if (any(dispatchThreadId >= uint3(width, height, depth)))
    return;

  const AtmosphereParameters atmosphere = atmosphereParameters();

  const float2 uv    = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);
  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  float3 rayDirection         = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
  const float3 sunDirection   = sunDirectionFromFrame(g_frameData);

  const float3 planetPosition = worldToPlanetPosition(cameraPosition);

  float3 rayOrigin         = planetPosition;
  float distanceToSliceKm  = aerialPerspectiveSliceUvToDistance((float(dispatchThreadId.z) + 0.5f) / float(depth));
  if (!moveToTopAtmosphere(rayOrigin, rayDirection, atmosphere.topRadius))
  {
    g_atmosphereAerialPerspective[dispatchThreadId] = float4(0.0f, 0.0f, 0.0f, 1.0f);
    return;
  }

  // Froxels that reach below the ground are pushed back onto it, so their march stays in the air.
  const float groundRadius = atmosphere.bottomRadius + ATMOSPHERE_PLANET_RADIUS_OFFSET_KM;
  float3 slicePosition     = rayOrigin + distanceToSliceKm * rayDirection;
  if (length(slicePosition) < groundRadius)
  {
    slicePosition    = normalize(slicePosition) * groundRadius;
    rayDirection     = normalize(slicePosition - rayOrigin);
    distanceToSliceKm = length(slicePosition - rayOrigin);
  }

  // Close froxels cover a few meters and need almost no steps, the far ones need all of them.
  const uint samples = uint(max(1.0f, float(dispatchThreadId.z + 1) * 2.0f));
  const SingleScatteringResult sample = integrateScatteredLuminance(rayOrigin,
                                                                   rayDirection,
                                                                   sunDirection,
                                                                   atmosphere,
                                                                   false,
                                                                   true,
                                                                   false,
                                                                   samples,
                                                                   distanceToSliceKm,
                                                                   g_atmosphereTransmittance,
                                                                   g_linearClampSampler);

  // The grid holds one transmittance for all channels (the mean), which is what the blend of the
  // apply pass can use.
  const float transmittance = dot(sample.transmittance, float3(1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f));

  g_atmosphereAerialPerspective[dispatchThreadId] = float4(sample.luminance, transmittance);
}
