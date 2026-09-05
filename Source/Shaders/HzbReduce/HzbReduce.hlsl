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

  const float2 uv = (float2(dtid.xy) + 0.5f) / float2(dims);
  g_hzbDst[idx]   = sampleHzbMin(g_hzbSrc, level - 1, uv, baseWidth, baseHeight);
}