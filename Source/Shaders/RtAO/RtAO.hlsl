// Ray traced ambient occlusion: a pair of short rays per half resolution pixel, straight out of the
// surface the geometry pass stored, and the share of them that found nothing becomes the occlusion the
// deferred shading multiplies its ambient by.
//
// Two things it has over the estimate it replaces. Over the screen space one: everything the screen
// cannot see - geometry out of frame, a surface at a glancing angle, what stands behind the pixel
// itself. Over the probe volume: scale. The probes stand metres apart, and occlusion at the scale of a
// kerb, a door frame or a chair leg is below what they can represent.
//
// The trace is short on purpose (RT_AO_DISTANCE): a ray that leaves the neighbourhood is no longer an
// occlusion question, it is the volume's and the environment's.
#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

#include "Include/Utils.hlsli"
#include "Include/Octahedral.hlsli"

// The camera helpers (the far plane position of a screen ray) come with the atmosphere header, as the
// deferred shading takes them.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_gBufferUV : register(t0);
Texture2D<float4> g_gBufferNormalTangent : register(t1);
Texture2D<float>  g_sceneDepth : register(t2);
RaytracingAccelerationStructure g_sceneTlas : register(t3);

SamplerState g_linearClampSampler : register(s0);
SamplerState g_pointClampSampler : register(s1);

RWTexture2D<float> g_ao : register(u0);

// A cheap per-pixel sequence: neighbouring pixels and the rays within a pixel all start somewhere else
// in the turn, so what noise is left is fine grain rather than a pattern the eye can find.
float sequence(uint2 pixel, uint index)
{
  uint h = (pixel.x * 1973u) ^ (pixel.y * 9277u) ^ (index * 26699u);
  h = (h ^ (h >> 15u)) * 2246822519u;
  h = (h ^ (h >> 13u)) * 3266489917u;
  return float((h ^ (h >> 16u)) & 0x00FFFFFFu) / float(0x01000000u);
}

// A tangent frame around a normal, the branchless way (Duff et al).
void tangentFrame(float3 normal, out float3 tangent, out float3 bitangent)
{
  const float sign_ = normal.z >= 0.0f ? 1.0f : -1.0f;
  const float a     = -1.0f / (sign_ + normal.z);
  const float b     = normal.x * normal.y * a;
  tangent   = float3(1.0f + sign_ * normal.x * normal.x * a, sign_ * b, -sign_ * normal.x);
  bitangent = float3(b, sign_ + normal.y * normal.y * a, -sign_ * normal.y);
}

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  // One thread per two by two block of the render target, as the reflections do.
  const uint2 halfPixel = dispatchThreadId.xy;
  const uint2 pixel     = halfPixel * 2u;

  uint2 size;
  g_ao.GetDimensions(size.x, size.y);
  if (halfPixel.x >= size.x || halfPixel.y >= size.y)
    return;

#if RT_AO_DEBUG_WHITE
  // Temporary bisect, see EngineSettings.h: no trace, no depth, just a written texel.
  g_ao[halfPixel] = 1.0f;
  return;
#endif

  const float2 uv    = (float2(pixel) + 0.5f) / (float2(size) * 2.0f);
  const float  depth = g_sceneDepth.Load(int3(pixel, 0));
  if (depth >= 1.0f)
  {
    g_ao[halfPixel] = 1.0f;
    return;
  }

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
  const float3 viewForward    = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);
  const float  projectionA    = g_frameData.renderCamera.proj[2][2];
  const float  nearPlane      = -g_frameData.renderCamera.proj[3][2] / projectionA;
  const float  viewDepth      = nearPlane / max(1.0f - depth / projectionA, 1.0e-6f);
  const float3 positionW      = cameraPosition + rayDirection * (viewDepth / max(dot(rayDirection, viewForward), 1.0e-3f));

  const float3 normalW = decodeOctahedral(g_gBufferNormalTangent.Load(int3(pixel, 0)).xy);

  float3 tangent;
  float3 bitangent;
  tangentFrame(normalW, tangent, bitangent);

  const float3 origin = positionW + normalW * RT_AO_NORMAL_BIAS;

  float unoccluded = 0.0f;
  for (uint ray = 0; ray < RT_AO_RAYS; ++ray)
  {
    // Cosine weighted around the normal: what a surface actually gathers, so the share of rays that
    // escape is the visibility the ambient should be multiplied by.
    const float u     = sequence(pixel, ray * 2u);
    const float v     = sequence(pixel, ray * 2u + 1u);
    const float r     = sqrt(u);
    const float phi   = 6.2831853f * v;
    const float3 dir  = normalize(tangent * (r * cos(phi)) + bitangent * (r * sin(phi)) + normalW * sqrt(max(1.0f - u, 0.0f)));

    RayDesc rayDesc;
    rayDesc.Origin    = origin;
    rayDesc.Direction = dir;
    rayDesc.TMin      = RT_AO_NORMAL_BIAS;
    rayDesc.TMax      = RT_AO_DISTANCE;

    // The same trace the engine's own shadow pass runs: no early-out flag, the opaque hit commits
    // itself and the query reports it. One thing it must not answer is a surface seen from behind -
    // a ray that leaves its own surface at a grazing angle finds its neighbours' backs, and those are
    // not occlusion, they are the geometry the ray is standing between.
    RayQuery<RAY_FLAG_CULL_BACK_FACING_TRIANGLES> query;
    query.TraceRayInline(g_sceneTlas, RAY_FLAG_CULL_BACK_FACING_TRIANGLES, 0xFF, rayDesc);
    while (query.Proceed())
    {
    }

    // What darkens a surface is what stands right next to it: a hit at the far end of the ray is no more
    // occlusion than a miss, so each hit counts for the square of how far along the ray it landed. A wall
    // a metre out leaves the surface alone; the inside of a groove takes the whole ray away.
    const float reach = query.CommittedStatus() == COMMITTED_TRIANGLE_HIT
                            ? saturate(query.CommittedRayT() / RT_AO_DISTANCE)
                            : 1.0f;
    unoccluded += reach * reach;
  }

  g_ao[halfPixel] = unoccluded / float(RT_AO_RAYS);
}
