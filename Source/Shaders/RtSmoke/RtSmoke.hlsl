#include "SharedRenderTypes.h"

// The camera helper that turns a screen position into a world space ray lives in the atmosphere
// header; this shader only needs that part of it, not the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

RaytracingAccelerationStructure g_sceneTlas : register(t0);
RWTexture2D<float4> g_rtDebug : register(u0);

// Debug view of the ray tracing foundation: one primary ray per pixel through the scene's
// acceleration structure. A ray that found nothing keeps the miss colour, a hit is drawn in green -
// brighter the closer it is - so that a glance tells geometry from the background and near from far.
// The distance the ray travelled lands in alpha, which is what a comparison against the rasterized
// depth reads.
static const float3 c_missColor = float3(0.08f, 0.16f, 0.32f);

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const uint2 pixel = dispatchThreadId.xy;
  if (any(pixel >= (uint2)g_frameData.resolution))
    return;

  const float2 uv             = (float2(pixel) + 0.5f) / g_frameData.resolution;
  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);

  RayDesc ray;
  ray.Origin    = cameraPosition;
  ray.Direction = rayDirection;
  ray.TMin      = 0.0f;
  ray.TMax      = RT_DEBUG_VIEW_DISTANCE * 4.0f;

  RayQuery<RAY_FLAG_NONE> query;
  query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, 0xFF, ray);
  while (query.Proceed())
  {
  }

  if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
  {
    g_rtDebug[pixel] = float4(c_missColor, 0.0f);
    return;
  }

  const float distance = query.CommittedRayT();
  const float proximity = saturate(1.0f - distance / RT_DEBUG_VIEW_DISTANCE);
  g_rtDebug[pixel] = float4(float3(0.15f, 0.85f, 0.15f) * (0.1f + 0.9f * proximity), distance);
}
