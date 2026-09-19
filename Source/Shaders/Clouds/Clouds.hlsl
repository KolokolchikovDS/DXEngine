#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Atmosphere.hlsli>
#include <Include/Clouds.hlsli>
#include <Include/CloudsMarch.hlsli>
#include <Include/Hash.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

// Two numbers the frame data does not carry: which frame this is (the dithering walks along with
// it) and whether the accumulated buffer of the last frames holds anything worth blending in.
cbuffer CloudPushConstants : register(b1)
{
  uint g_cloudFrameIndex;
  uint g_cloudHistoryValid;
}

// Atmosphere.hlsli declares the multiple scattering table at t1 whenever a shader does not opt out
// of it: the clouds read it as the ambient light of the medium, so that register stays its own.
Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float> g_sceneDepth : register(t2);
Texture3D<float4> g_cloudNoiseShape : register(t3);
Texture3D<float4> g_cloudNoiseDetail : register(t4);
Texture2D<float4> g_cloudWeatherMap : register(t5);
Texture2D<float4> g_cloudsHistory : register(t6);
SamplerState g_linearClampSampler : register(s0);
SamplerState g_pointClampSampler : register(s1);
SamplerState g_linearWrapSampler : register(s2);
RWTexture2D<float4> g_cloudsColor : register(u0);

// Offset of the march inside its first step, one value in [0, 1) per pixel. The golden ratio
// conjugate is what makes the sequence low discrepancy - consecutive values spread evenly over the
// step - and the pixel hash scatters the phase across the screen. It advances with the frame, so
// the temporal accumulation can average the dithering away instead of freezing it into the picture.
float cloudMarchOffset(uint2 pixel, uint frameIndex)
{
  const uint sequenceIndex = (hash(pixel.x ^ (pixel.y << 16u)) & 0x3FFu) + (frameIndex & 63u) * 1024u;
  return frac(float(sequenceIndex) * 0.75487766624669276005f + 0.5f);
}

// Where this pixel's ray met the layer, projected with the previous frame's camera: a cloud has no
// motion of its own, so the camera is the whole story of the reprojection.
float2 cloudHistoryUv(float3 planetPosition, float3 rayDirection, float distanceKm)
{
  const float3 worldPosition = planetToWorldPosition(planetPosition + rayDirection * distanceKm);
  const float4 previousClip  = mul(float4(worldPosition, 1.0f), g_frameData.prevRenderViewProj);
  if (previousClip.w <= 0.0f)
    return float2(-1.0f, -1.0f);

  const float2 previousNdc = previousClip.xy / previousClip.w;
  return float2(previousNdc.x * 0.5f + 0.5f, 0.5f - previousNdc.y * 0.5f);
}

// The cloud march. It runs over the render size divided by CLOUDS_RESOLUTION_DIVISOR - it is the
// most expensive pass in the frame - and writes the light the clouds scatter toward the camera in
// rgb together with, in alpha, the factor everything behind them is left with, so that the sky
// background composites the two with a single multiply-add. What it writes is blended with the
// accumulated buffer of the last frames: the march dithers its first step per pixel, and averaging
// that noise over a handful of frames is what turns the dithering into a smooth gradient.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_cloudsColor.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  // Debug views and the night look keep the flat background they have without clouds, exactly like
  // the sky background pass does. The history follows the identity, so a mode change clears it in
  // the frame it happens.
  if (g_frameData.renderMode != RENDER_MODE_LIT)
  {
    g_cloudsColor[dispatchThreadId.xy] = float4(0.0f, 0.0f, 0.0f, 1.0f);
    return;
  }

  const float2 uv = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
  const float3 sunDirection   = sunDirectionFromFrame(g_frameData);
  const float3 planetPosition = worldToPlanetPosition(cameraPosition);

  // The march stops at whatever the opaque passes drew: the depth they left is the distance along
  // this ray at which the layer can no longer be seen.
  const float depth = g_sceneDepth.SampleLevel(g_pointClampSampler, uv, 0.0f);
  float sceneDistance = 1e6f;
  if (depth < 1.0f)
  {
    const float viewDepth    = viewDepthFromBuffer(depth, CAMERA_Z_NEAR, CAMERA_Z_FAR);
    const float3 viewForward = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);
    sceneDistance            = viewDepth / max(dot(rayDirection, viewForward), 1e-3f) * ATMOSPHERE_WORLD_TO_KM;
  }

  const CloudResources resources = {g_cloudNoiseShape, g_cloudNoiseDetail, g_cloudWeatherMap,
                                    g_atmosphereTransmittance, g_linearWrapSampler, g_linearClampSampler};

  float layerMidDistance = 0.0f;
  float4 current = cloudRayMarch(resources,
                                 planetPosition,
                                 rayDirection,
                                 sunDirection,
                                 atmosphereParameters(),
                                 sceneDistance,
                                 CLOUDS_STEPS,
                                 CLOUDS_LIGHT_STEPS,
                                 cloudMarchOffset(dispatchThreadId.xy, g_cloudFrameIndex),
                                 layerMidDistance);

  // Blend what this frame found with what the last frames accumulated, looked up where the ray met
  // the layer back then. The transmittance is the depth of a cloud, so how far the two disagree is
  // how much of the history came from a cloud that is no longer on this ray.
  if (g_cloudHistoryValid != 0 && layerMidDistance > 0.0f)
  {
    const float2 historyUv = cloudHistoryUv(planetPosition, rayDirection, layerMidDistance);
    if (all(historyUv >= 0.0f) && all(historyUv <= 1.0f))
    {
      const float4 history      = g_cloudsHistory.SampleLevel(g_linearClampSampler, historyUv, 0.0f);
      const float agreement     = 1.0f - saturate(abs(history.a - current.a) / CLOUDS_TEMPORAL_REJECTION);
      const float currentWeight = lerp(1.0f, CLOUDS_TEMPORAL_BLEND, agreement);
      current = lerp(history, current, currentWeight);
    }
  }

  g_cloudsColor[dispatchThreadId.xy] = current;
}
