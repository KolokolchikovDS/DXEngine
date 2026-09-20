// RAB_NeighborSelection.hlsli — the neighbor selection heuristic of the path tracer's spatial
// resampling.
//
// ReSTIR DI does not use it: its spatial neighbors come from the offset table (see
// Rtxdi/DI/SpatioTemporalResampling.hlsli), not from a selection pass. The hook answers with what this
// integration does have - the previous frame's G-buffer, resolved through the same bridge function the
// resampling reprojects with - so that a path tracer ported onto this pass has one place to grow.

#ifndef RAB_NEIGHBOR_SELECTION_HLSLI
#define RAB_NEIGHBOR_SELECTION_HLSLI

#include "RAB_Surface.hlsli"

bool RAB_GetNeighborSelectionSurface(int2 pixelPosition, out float3 worldNormal, out float3 worldPos, out float viewDepth)
{
  const RAB_Surface surface = RAB_GetGBufferSurface(pixelPosition, true);

  worldNormal = RAB_GetSurfaceNormal(surface);
  worldPos = RAB_GetSurfaceWorldPos(surface);
  viewDepth = RAB_GetSurfaceLinearDepth(surface);

  return RAB_IsSurfaceValid(surface);
}

#endif // RAB_NEIGHBOR_SELECTION_HLSLI
