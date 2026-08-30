#pragma once

#include "SharedRenderTypes.h"


float getMaxScale(float4x4 worldMatrix)
{
  float sx = length(float3(worldMatrix[0][0], worldMatrix[0][1], worldMatrix[0][2]));
  float sy = length(float3(worldMatrix[1][0], worldMatrix[1][1], worldMatrix[1][2]));
  float sz = length(float3(worldMatrix[2][0], worldMatrix[2][1], worldMatrix[2][2]));
  return max(sx, max(sy, sz));
}

uint selectLOD(
    uint lodsOffset,
    uint lodsCount,
    float dist,
    float maxScale,
    float4x4 proj,
    float2 resolution,
    StructuredBuffer<MeshLod> meshLods)
{
  if (lodsCount <= 1)
    return 0;

  const float thresholdPixels = 1.0f; // TODO: move to settings.

  float errorToPixels = (proj[1][1] * resolution.y * 0.5f) / max(dist, 1e-5f);

  uint selectedLod = 0;

  for (uint i = 1; i < lodsCount; ++i)
  {
    float spatialError = meshLods[lodsOffset + i].error * maxScale;
    float pixelError   = spatialError * errorToPixels;

    if (pixelError <= thresholdPixels)
      selectedLod = i;
    else
      break;
  }

  return selectedLod;
}