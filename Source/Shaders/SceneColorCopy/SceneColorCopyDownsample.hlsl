#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>

Texture2D<float4> g_bloomSource : register(t0);
SamplerState g_linearClampSampler : register(s0);
RWTexture2D<float4> g_bloomOutput : register(u0);

float3 sampleSource(float2 uv, float2 offset)
{
  return g_bloomSource.Sample(g_linearClampSampler, uv + offset).rgb;
}

// One level of the frame copy's mip chain: the transmissive materials sample that chain by roughness,
// so the levels are the blur of the transmitted image. 13 tap box of the level above, same kernel the
// bloom pyramid uses.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_bloomOutput.GetDimensions(width, height);
  if (dtid.x >= width || dtid.y >= height)
    return;

  uint sourceWidth  = 0;
  uint sourceHeight = 0;
  g_bloomSource.GetDimensions(sourceWidth, sourceHeight);

  const float2 uv    = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float2 texel = 1.0f / float2(sourceWidth, sourceHeight);

  const float3 corner = (sampleSource(uv, float2(-2.0f, 2.0f) * texel)
                         + sampleSource(uv, float2(2.0f, 2.0f) * texel)
                         + sampleSource(uv, float2(-2.0f, -2.0f) * texel)
                         + sampleSource(uv, float2(2.0f, -2.0f) * texel))
                        * 0.03125f;
  const float3 edge   = (sampleSource(uv, float2(0.0f, 2.0f) * texel)
                         + sampleSource(uv, float2(-2.0f, 0.0f) * texel)
                         + sampleSource(uv, float2(2.0f, 0.0f) * texel)
                         + sampleSource(uv, float2(0.0f, -2.0f) * texel))
                        * 0.0625f;
  const float3 inner  = (sampleSource(uv, float2(-1.0f, 1.0f) * texel)
                         + sampleSource(uv, float2(1.0f, 1.0f) * texel)
                         + sampleSource(uv, float2(-1.0f, -1.0f) * texel)
                         + sampleSource(uv, float2(1.0f, -1.0f) * texel))
                        * 0.125f;
  const float3 center = sampleSource(uv, float2(0.0f, 0.0f)) * 0.125f;

  g_bloomOutput[dtid.xy] = float4(corner + edge + inner + center, 1.0f);
}
