// RAB_RTShaders.hlsli - how this bridge traces: one inline ray query per visibility question, against
// the scene's top level structure.
//
// Which hits block a light, and which do not, is the question the engine's own ray traced shadow pass
// answers from the per instance material flags, and this pass asks it the same way: the structure
// carries the transparent and transmissive answer (RAY_FLAG_CULL_NON_OPAQUE drops every instance the
// host builds as non-opaque before it can be committed), and a committed hit of an alpha masked
// material is tested the way the raster cascades clip it - sample the base color alpha at the hit's
// triangle, and let the ray through where it is below the cutoff. Alpha masked glass without this test
// blocks as a whole instance and casts a shadow in the shape of its texture, which the cascades never
// do: they clip the same geometry and leave the openings lit.

#ifndef RAB_RT_SHADERS_HLSLI
#define RAB_RT_SHADERS_HLSLI

#include "RAB_RayPayload.hlsli"
#include "RAB_Buffers.hlsli"
#include "Include/Utils.hlsli"

// The instance mask keeps every instance the scene publishes (the host gives each of them the same mask
// bit). The first hit does not end the search: an alpha rejected hit needs the ray to continue.
#define RTXDI_VISIBILITY_RAY_FLAGS (RAY_FLAG_CULL_NON_OPAQUE)
#define RTXDI_VISIBILITY_INSTANCE_MASK 0xFF

// The alpha of the committed hit, tested the way the ray traced shadow pass tests it: the ray tracing
// vertices carry positions and the first UV set, so the hit's uv0 comes from the triangle it reports.
float RAB_GetVisibilityHitAlpha(RayQuery<RTXDI_VISIBILITY_RAY_FLAGS> query)
{
  const uint instanceIndex = query.CommittedInstanceID();
  const GpuMaterialData material = g_materials[g_rtInstanceData[instanceIndex].materialIndex];

  const uint primitiveIndex = query.CommittedPrimitiveIndex();
  const uint indexBase      = g_rtInstanceData[instanceIndex].indexOffsetBytes + primitiveIndex * 12;
  const uint index0         = g_rtIndices.Load(indexBase + 0);
  const uint index1         = g_rtIndices.Load(indexBase + 4);
  const uint index2         = g_rtIndices.Load(indexBase + 8);

  const uint stride   = sizeof(float) * RT_VERTEX_STRIDE_FLOATS;
  const uint uvOffset = sizeof(float) * 3;

  const float2 uv0 = float2(g_rtVertices.Load<float>(g_rtInstanceData[instanceIndex].vertexOffsetBytes + index0 * stride + uvOffset),
                            g_rtVertices.Load<float>(g_rtInstanceData[instanceIndex].vertexOffsetBytes + index0 * stride + uvOffset + 4));
  const float2 uv1 = float2(g_rtVertices.Load<float>(g_rtInstanceData[instanceIndex].vertexOffsetBytes + index1 * stride + uvOffset),
                            g_rtVertices.Load<float>(g_rtInstanceData[instanceIndex].vertexOffsetBytes + index1 * stride + uvOffset + 4));
  const float2 uv2 = float2(g_rtVertices.Load<float>(g_rtInstanceData[instanceIndex].vertexOffsetBytes + index2 * stride + uvOffset),
                            g_rtVertices.Load<float>(g_rtInstanceData[instanceIndex].vertexOffsetBytes + index2 * stride + uvOffset + 4));

  const float2 barycentrics = query.CommittedTriangleBarycentrics();
  const float2 uv           = uv0 * (1.0f - barycentrics.x - barycentrics.y) + uv1 * barycentrics.x + uv2 * barycentrics.y;

  const float2 textureUv = resolveMaterialUv(uv, uv, material.baseColorTransform);
  return sampleMaterialTexture(material.baseColorTextureIndex, textureUv, material.flags).a;
}

// Traces from a point towards a light sample. Returns true while nothing blocks the way, which is what
// the SDK means by conservative visibility: a hit that is not a blocker must not turn into a shadow.
// endClip is the volume around the light the ray stays out of: the light's own fixture occupies it, and
// without it the ray ends inside the lamp's glass and reports the lamp as its own occluder (see
// RTXDI_LOCAL_LIGHT_VISIBILITY_CLIP - the raster local shadows drop the same volume with the near plane
// of their shadow projection).
bool RAB_TraceVisibilityRay(float3 rayOrigin, float3 targetPosition, float endClip)
{
  const float3 toTarget = targetPosition - rayOrigin;
  const float distanceToTarget = length(toTarget);
  const float blockedDistance = distanceToTarget - endClip;

  // A light sample closer to the surface than the ray's own bias cannot be occluded by anything the
  // ray could still see.
  if (blockedDistance <= RTXDI_VISIBILITY_RAY_BIAS)
    return true;

  const float3 direction = toTarget / distanceToTarget;

  RayDesc ray;
  ray.Origin = rayOrigin;
  ray.Direction = direction;
  ray.TMin = 0.0f;
  ray.TMax = blockedDistance - RTXDI_VISIBILITY_RAY_BIAS;

  // A masked material blocks where its texture is opaque and lets the light through where it is not, so
  // a hit may take several attempts to answer the question - bounded, because a bush is many cards deep.
  for (uint attempt = 0; attempt < RT_SHADOW_MAX_ALPHA_HITS; ++attempt)
  {
    RayQuery<RTXDI_VISIBILITY_RAY_FLAGS> query;
    query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, RTXDI_VISIBILITY_INSTANCE_MASK, ray);

    while (query.Proceed())
    {
    }

    if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
      return true;

    const uint instanceIndex = query.CommittedInstanceID();
    const GpuMaterialData material = g_materials[g_rtInstanceData[instanceIndex].materialIndex];
    if ((material.flags & MATERIAL_FLAG_ALPHA_MASK) == 0)
      return false;

    if (RAB_GetVisibilityHitAlpha(query) >= material.alphaCutoff)
      return false;

    const float advance = query.CommittedRayT() + RT_SHADOW_RETRACE_EPSILON;
    ray.Origin += direction * advance;
    ray.TMax -= advance;
    if (ray.TMax <= 0.0f)
      return true;
  }

  return true;
}

#endif // RAB_RT_SHADERS_HLSLI
