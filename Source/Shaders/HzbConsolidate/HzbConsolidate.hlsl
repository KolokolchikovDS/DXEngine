#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

StructuredBuffer<float> g_hzbSrc : register(t0);
RWStructuredBuffer<float> g_hzbDst : register(u0);

[numthreads(64, 1, 1)]
void CS(uint tid : SV_DispatchThreadID)
{
  const float baseWidth  = g_frameData.hzbResolution.x;
  const float baseHeight = g_frameData.hzbResolution.y;
  const uint levelCount  = max(g_frameData.hzbLevelCount, 0u);

  // Copy the odd pyramid levels that were built into the scratch buffer back into the main one.
  uint t = tid;
  for (uint level = 1; level < levelCount; level += 2)
  {
    const uint2 dims = getHzbLevelDims(level, baseWidth, baseHeight);
    const uint count = dims.x * dims.y;
    if (t < count)
    {
      const uint2 p   = uint2(t % dims.x, t / dims.x);
      const uint base = getHzbLevelBaseOffset(level, baseWidth, baseHeight);
      const uint idx  = base + p.y * dims.x + p.x;
      g_hzbDst[idx]   = g_hzbSrc[idx];
      return;
    }
    t -= count;
  }
}