// RAB_VisibilityTest.hlsli — the visibility questions the SDK asks between a surface and a light
// sample, and how this bridge answers them.
//
// All of them are conservative in the SDK's sense: a hit that is not a blocker must not turn into a
// shadow, and where the engine cannot tell, the light stays visible. The rays themselves are traced by
// RAB_TraceVisibilityRay (RAB_RTShaders.hlsli), which is also where the transparent and transmissive
// rule lives.

#ifndef RAB_VISIBILITY_TEST_HLSLI
#define RAB_VISIBILITY_TEST_HLSLI

#include "RAB_LightSample.hlsli"
#include "RAB_RTShaders.hlsli"
#include "RAB_Surface.hlsli"

// The same question asked of a point in space rather than of a light sample.
bool RAB_GetConservativeVisibility(RAB_Surface surface, float3 samplePosition)
{
  const float3 rayOrigin = RAB_GetSurfaceWorldPos(surface) + RAB_GetSurfaceGeoNormal(surface) * RT_SHADOW_NORMAL_BIAS;
  return RAB_TraceVisibilityRay(rayOrigin, samplePosition, 0.0f);
}

// Whether anything stands between the surface and a light sample. The ray starts a normal bias above
// the surface, the same lift the engine's ray traced shadow pass uses, so that a surface does not
// shadow itself through the quantization of its own depth and normal. It stops short of the light by
// the sample's own clip: what stands in that volume is the fixture the light is mounted in, not an
// occluder.
bool RAB_GetConservativeVisibility(RAB_Surface surface, RAB_LightSample lightSample)
{
  const float3 rayOrigin = RAB_GetSurfaceWorldPos(surface) + RAB_GetSurfaceGeoNormal(surface) * RT_SHADOW_NORMAL_BIAS;
  return RAB_TraceVisibilityRay(rayOrigin, lightSample.position, lightSample.visibilityClip);
}

// The temporal form of the same test. The engine keeps one top level structure per frame, so there is
// no previous frame structure to trace into: the current one stands in, which is what the SDK allows
// when the previous structure is not available. It costs a little transient bias on moving geometry,
// and it only runs when the host asks for ray traced bias correction.
bool RAB_GetTemporalConservativeVisibility(RAB_Surface currentSurface, RAB_Surface previousSurface, RAB_LightSample lightSample)
{
  return RAB_GetConservativeVisibility(currentSurface, lightSample);
}

bool RAB_GetTemporalConservativeVisibility(RAB_Surface currentSurface, RAB_Surface previousSurface, float3 samplePosition)
{
  return RAB_GetConservativeVisibility(currentSurface, samplePosition);
}

#endif // RAB_VISIBILITY_TEST_HLSLI
