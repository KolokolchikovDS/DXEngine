#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D g_sceneDepth : register(t0);
RWStructuredBuffer<float> g_hzbCurr : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  const float baseWidth  = g_frameData.hzbResolution.x;
  const float baseHeight = g_frameData.hzbResolution.y;

  const uint2 dims = getHzbLevelDims(0, baseWidth, baseHeight);
  if (dtid.x >= dims.x || dtid.y >= dims.y)
    return;

  const uint base = getHzbLevelBaseOffset(0, baseWidth, baseHeight);
  const uint idx  = base + dtid.y * dims.x + dtid.x;

  // Store the reversed depth so a larger value always means "closer to the camera".
  g_hzbCurr[idx] = 1.0f - g_sceneDepth.Load(int3(dtid.xy, 0)).x;
}