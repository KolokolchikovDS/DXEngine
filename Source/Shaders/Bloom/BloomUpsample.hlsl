#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>

Texture2D<float4> g_bloomOwn : register(t0);
Texture2D<float4> g_bloomScatter : register(t1);
SamplerState g_linearClampSampler : register(s0);
RWTexture2D<float4> g_bloomOutput : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_bloomOutput.GetDimensions(width, height);
  if (dtid.x >= width || dtid.y >= height)
    return;

  const float2 uv    = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float2 texel = 1.0f / float2(width, height);

  // 3x3 tent of the coarser level: one texel here is half a texel there, so four bilinear taps plus
  // the center (weights 1,1,1,1,4 normalized by 8) spread every level over the sharper one.
  float3 scattered = g_bloomScatter.Sample(g_linearClampSampler, uv + float2(-1.0f, 1.0f) * texel).rgb;
  scattered += g_bloomScatter.Sample(g_linearClampSampler, uv + float2(1.0f, 1.0f) * texel).rgb;
  scattered += g_bloomScatter.Sample(g_linearClampSampler, uv + float2(-1.0f, -1.0f) * texel).rgb;
  scattered += g_bloomScatter.Sample(g_linearClampSampler, uv + float2(1.0f, -1.0f) * texel).rgb;
  scattered += g_bloomScatter.Sample(g_linearClampSampler, uv).rgb * 4.0f;
  scattered *= 0.125f * BLOOM_SCATTER;

  // The own level keeps its bright pass: every level of the pyramid ends up in the result, the
  // coarser ones with a wider spread.
  const float3 own = g_bloomOwn.Sample(g_linearClampSampler, uv).rgb;

  g_bloomOutput[dtid.xy] = float4(own + scattered, 1.0f);
}
