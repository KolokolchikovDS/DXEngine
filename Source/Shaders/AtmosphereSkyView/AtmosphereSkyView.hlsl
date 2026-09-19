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
RWTexture2D<float4> g_atmosphereSkyView : register(u0);

// Sky-view table: the radiance of the distant sky for the camera's altitude and the current sun.
// It is a small latitude/longitude table anchored on the camera, which is what makes the sky
// affordable per pixel: the full march runs here once, and the background pass only looks the
// result up. Rebuilt every frame, since both the camera and the sun move.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_atmosphereSkyView.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  const AtmosphereParameters atmosphere = atmosphereParameters();
  const float2 uv                       = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);

  // The table describes the sky of a camera at an altitude, and under the ground plane there is none:
  // the ray geometry below the surface is inside out and turns the horizon and the ground with it.
  // Clamping to the surface keeps the sky looking like a sky while the camera is under the floor.
  const float cameraAltitude  = max(g_frameData.renderCameraPosition.y, ATMOSPHERE_PLANET_RADIUS_OFFSET_KM * 1000.0f);
  const float3 planetPosition = worldToPlanetPosition(
      float3(g_frameData.renderCameraPosition.x, cameraAltitude, g_frameData.renderCameraPosition.z));
  const float viewHeight      = length(planetPosition);

  const float3 sunDirection    = normalize(-g_frameData.sun.directionAndIntensity.xyz);
  const float sunZenithCosAngle = sunDirection.y;
  const float3 tableSunDirection = float3(sqrt(saturate(1.0f - sunZenithCosAngle * sunZenithCosAngle)), sunZenithCosAngle, 0.0f);

  float viewZenithCosAngle = 0.0f;
  float lightViewCosAngle  = 0.0f;
  uvToSkyViewLutParams(atmosphere, viewZenithCosAngle, lightViewCosAngle, viewHeight, uv);

  // Rebuild the ray the table texel stands for: the table frame has the up axis along +Y and the
  // sun in the X-Y plane, so both the view zenith angle and the angle to the sun on the
  // horizontal plane are what the lookup needs.
  const float viewZenithSinAngle = sqrt(saturate(1.0f - viewZenithCosAngle * viewZenithCosAngle));
  const float lightViewSinAngle  = sqrt(saturate(1.0f - lightViewCosAngle * lightViewCosAngle));
  const float3 rayDirection = float3(viewZenithSinAngle * lightViewCosAngle, viewZenithCosAngle, viewZenithSinAngle * lightViewSinAngle);

  float3 rayOrigin = planetPosition;
  if (!moveToTopAtmosphere(rayOrigin, rayDirection, atmosphere.topRadius))
  {
    g_atmosphereSkyView[dispatchThreadId.xy] = float4(0.0f, 0.0f, 0.0f, 1.0f);
    return;
  }

  // The ground bounce is on: below the horizon the table has to hold the lit planet, which is
  // what the background and the environment bake both read down there.
  const SingleScatteringResult sample = integrateScatteredLuminance(rayOrigin,
                                                                   rayDirection,
                                                                   tableSunDirection,
                                                                   atmosphere,
                                                                   true,
                                                                   true,
                                                                   true,
                                                                   0,
                                                                   ATMOSPHERE_MAX_DISTANCE_KM,
                                                                   g_atmosphereTransmittance,
                                                                   g_linearClampSampler);

  g_atmosphereSkyView[dispatchThreadId.xy] = float4(sample.luminance, 1.0f);
}
