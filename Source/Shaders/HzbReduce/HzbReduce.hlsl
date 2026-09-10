#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_level;
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

StructuredBuffer<float> g_hzbSrc : register(t0);
RWStructuredBuffer<float> g_hzbDst : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  const uint level = g_level;
  const float baseWidth  = g_frameData.hzbResolution.x;
  const float baseHeight = g_frameData.hzbResolution.y;

  const uint2 dims = getHzbLevelDims(level, baseWidth, baseHeight);
  if (dtid.x >= dims.x || dtid.y >= dims.y)
    return;

  const uint base = getHzbLevelBaseOffset(level, baseWidth, baseHeight);
  const uint idx  = base + dtid.y * dims.x + dtid.x;

  // 4x4 min over the source texels around the footprint center. A dst texel covers up
  // to 3x3 src texels on non-power-of-two sizes (s = src/dst <= 3); the classic 2x2
  // around the center can miss up to ~1 texel slivers there, making coarse mips closer
  // than the true farthest (non-conservative = false culls). The 4x4 window provably
  // covers the footprint for s <= 3; the extra border can only lower the min (safe).
  const uint2 srcDims = getHzbLevelDims(level - 1, baseWidth, baseHeight);
  const float2 srcTexel = (float2(dtid.xy) + 0.5f) * float2(srcDims) / float2(dims) - 0.5f;
  const int2 center = int2(floor(srcTexel));

  const uint srcBase = getHzbLevelBaseOffset(level - 1, baseWidth, baseHeight);
  const uint srcRow  = uint(srcDims.x);

  float dstMin = 1.0f;
  for (int oy = -1; oy <= 2; ++oy)
    for (int ox = -1; ox <= 2; ++ox)
    {
      int2 coord = clamp(center + int2(ox, oy), int2(0, 0), int2(srcDims) - 1);
      dstMin     = min(dstMin, g_hzbSrc[srcBase + uint(coord.y) * srcRow + uint(coord.x)]);
    }
  g_hzbDst[idx] = dstMin;
}
