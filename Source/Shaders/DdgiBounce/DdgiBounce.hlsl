// The second bounce of the traced indirect light.
//
// A probe traces one ray, the ray stops on a surface, and what it carries back is what that surface
// reflects of the light the trace could see reaching it - the sun and the sky. That is one bounce. The
// light the volume has *already* gathered at that same point is the rest of it: light that arrived from
// other surfaces, which this surface reflects too. Adding it here, after the trace and before the
// blending kernels that consume the rays, is what turns the volume from a one bounce field into one that
// keeps climbing: each update samples what the previous update left, so the sequence settles on as many
// bounces as the light needs to stop changing.
//
// A pass of its own because the trace pass cannot take the atlases as bindings (it is bindless, and its
// pipeline state refuses the extra resources), while this one, like the blending passes, is not.
//
// It only touches rays that stopped on a front face: a miss carries the sky, and a backface hit carries
// no light at all - the blending drops those.
#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

#define HLSL
#define CONSTS_REGISTER b0
#define CONSTS_SPACE space0
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#include "Include/DdgiShaderConfig.hlsli"

#include <ddgi/include/ProbeCommon.hlsl>
#include <ddgi/include/DDGIRootConstants.hlsl>
#include <ddgi/Irradiance.hlsl>

StructuredBuffer<DDGIVolumeDescGPUPacked> g_ddgiVolumes   : register(t0);
Texture2DArray<float4>                    g_ddgiIrradiance : register(t1);
Texture2DArray<float4>                    g_ddgiDistance   : register(t2);
Texture2DArray<float4>                    g_ddgiProbeData  : register(t3);

SamplerState g_linearClampSampler : register(s0);

RWTexture2DArray<float4> g_probeRayData : register(u0);

[numthreads(64, 1, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const DDGIVolumeDescGPUPacked packedVolume = g_ddgiVolumes[GetDDGIVolumeConstantsIndex()];
  const DDGIVolumeDescGPU volume             = UnpackDDGIVolumeDescGPU(packedVolume);

  const uint probeRays = uint(volume.probeCounts.x * volume.probeCounts.y * volume.probeCounts.z) * uint(volume.probeNumRays);
  if (dispatchThreadId.x >= probeRays)
    return;

  // Only once the atlases hold something: before the first fill commits, a sample of them is a sample of
  // a texture no one has written, and one such value poisons every probe it reaches.
  if (asfloat(packedVolume.reserved.y) == 0.0f)
    return;

  const uint  probeIndex = dispatchThreadId.x / uint(volume.probeNumRays);
  const uint  rayIndex   = dispatchThreadId.x % uint(volume.probeNumRays);
  const uint3 coordinate = DDGIGetRayDataTexelCoords(int(rayIndex), int(probeIndex), volume);

  const float hitDistance = DDGILoadProbeRayDistance(g_probeRayData, coordinate, volume);

  // A miss carries the sky, a backface hit carries nothing, and a ray that ran its whole length never met
  // a surface: none of them has a point to gather indirect light at.
  if (hitDistance <= 0.0f || hitDistance >= volume.probeMaxRayDistance)
    return;

  const int3   probeCoords   = DDGIGetProbeCoords(int(probeIndex), volume);
  const float3 probePosition = DDGIGetProbeWorldPosition(probeCoords, volume, g_ddgiProbeData);
  const float3 directionW    = DDGIGetProbeRayDirection(int(rayIndex), volume);
  const float3 hitPosition   = probePosition + directionW * hitDistance;

  // The ray data has no room for the normal of the surface it stopped on, and that surface faces back
  // along the ray: the direction toward the probe stands in for it. A grazing hit is the case this gets
  // wrong, and it is also the case where the hemisphere barely matters.
  const float3 hitNormal = -directionW;

  DDGIVolumeResources resources;
  resources.probeIrradiance = g_ddgiIrradiance;
  resources.probeDistance   = g_ddgiDistance;
  resources.probeData       = g_ddgiProbeData;
  // The sampler the SDK's estimator samples the atlases with. Left unset it samples through a null
  // descriptor: the pass compiles, and its pipeline state refuses to create.
  resources.bilinearSampler = g_linearClampSampler;

  const float3 surfaceBias = DDGIGetSurfaceBias(hitNormal, directionW, volume);
  const float3 indirect =
      DDGIGetVolumeIrradiance(hitPosition, surfaceBias, hitNormal, volume, resources) * (1.0f / 3.14159265f);

  if (any(isnan(indirect)) || any(isinf(indirect)))
    return;

  // The bounce is the surface reflecting more light, so it should carry the same albedo the trace
  // multiplied the first bounce by - and the ray data has no room for it: rgb is the radiance and alpha
  // is the distance. Until the trace can afford to state it, the share carried here is one constant that
  // stands for a mid grey surface's albedo times the settling factor below one.
  // The share is stated per frame by the pass that dispatches this one, so the second bounce can be
  // switched off entirely and compared against itself.
  const float bounceScale = asfloat(packedVolume.reserved.z);
  if (bounceScale <= 0.0f)
    return;

  const float3 radiance = DDGILoadProbeRayRadiance(g_probeRayData, coordinate, volume);
  const float3 bounced  = max(radiance + indirect * RT_DDGI_BOUNCE_SCALE * bounceScale, 0.0f);

  DDGIStoreProbeRayFrontfaceHit(g_probeRayData, coordinate, volume, bounced, hitDistance);
}
