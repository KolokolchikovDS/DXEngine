// RAB_RTShaders.hlsli — how this bridge traces: one inline ray query per visibility question, against
// the scene's top level structure.
//
// Which hits block a light, and which do not, is the question the engine's own ray traced shadow pass
// answers from the per instance material flags (RtShadow.hlsl walks an alpha rejected hit's triangle
// and compares its alpha with the material's cutoff). This pass cannot ask those questions - its
// binding contract carries the light and reservoir buffers, the G-buffer and the structure, and no
// instance, vertex or index buffer - so the structure carries the answer instead: RAY_FLAG_CULL_NON_OPAQUE
// drops every instance the host builds as non-opaque before it can be committed, and a transparent or
// transmissive surface is exactly such an instance. Alpha masked geometry is opaque there and blocks,
// which is what its rendered shadow does as well.

#ifndef RAB_RT_SHADERS_HLSLI
#define RAB_RT_SHADERS_HLSLI

#include "RAB_RayPayload.hlsli"

// The first hit ends the search: a visibility ray only has to find one blocker. The instance mask
// keeps every instance the scene publishes (the host gives each of them the same mask bit).
#define RTXDI_VISIBILITY_RAY_FLAGS (RAY_FLAG_CULL_NON_OPAQUE | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH)
#define RTXDI_VISIBILITY_INSTANCE_MASK 0xFF

// Traces from a point towards a light sample. Returns true while nothing blocks the way, which is what
// the SDK means by conservative visibility: a hit that is not a blocker must not turn into a shadow.
bool RAB_TraceVisibilityRay(float3 rayOrigin, float3 targetPosition)
{
  const float3 toTarget = targetPosition - rayOrigin;
  const float distanceToTarget = length(toTarget);

  // A light sample closer to the surface than the ray's own bias cannot be occluded by anything the
  // ray could still see.
  if (distanceToTarget <= RTXDI_VISIBILITY_RAY_BIAS)
    return true;

  RayDesc ray;
  ray.Origin = rayOrigin;
  ray.Direction = toTarget / distanceToTarget;
  ray.TMin = 0.0f;
  ray.TMax = distanceToTarget - RTXDI_VISIBILITY_RAY_BIAS;

  RayQuery<RTXDI_VISIBILITY_RAY_FLAGS> query;
  query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, RTXDI_VISIBILITY_INSTANCE_MASK, ray);

  while (query.Proceed())
  {
  }

  return query.CommittedStatus() != COMMITTED_TRIANGLE_HIT;
}

#endif // RAB_RT_SHADERS_HLSLI
