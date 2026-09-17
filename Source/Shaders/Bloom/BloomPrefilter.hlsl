#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>

Texture2D<float4> g_sceneColor : register(t0);
SamplerState g_linearClampSampler : register(s0);
RWTexture2D<float4> g_bloomOutput : register(u0);

// Below (threshold - knee) nothing passes, above (threshold + knee) the whole color does; the
// quadratic in between keeps the transition from showing as a hard edge around bright sources.
float3 applyBrightThreshold(float3 color)
{
  const float brightness = max(color.r, max(color.g, color.b));
  const float curve      = clamp(brightness - BLOOM_THRESHOLD + BLOOM_SOFT_KNEE, 0.0f, 2.0f * BLOOM_SOFT_KNEE);
  const float weight     = max(curve * curve / (4.0f * BLOOM_SOFT_KNEE + 1e-5f), brightness - BLOOM_THRESHOLD);
  return color * (weight / max(brightness, 1e-5f));
}

// Karis weight: a single very bright pixel spreads over its neighbours instead of flickering as the
// pyramid resamples it.
float luminanceWeight(float3 color)
{
  return 1.0f / (dot(color, float3(0.2126f, 0.7152f, 0.0722f)) + 1e-4f);
}

// Sensor saturation: the sun disk carries orders of magnitude more radiance than an emissive surface,
// and unclamped it saturates every level of the pyramid and turns its glare into a wash. Scaling the
// whole colour keeps a coloured source's hue.
float3 clampSource(float3 color)
{
  const float peak = max(color.r, max(color.g, color.b));
  return color * min(1.0f, BLOOM_MAX_SOURCE / max(peak, 1e-5f));
}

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
  g_sceneColor.GetDimensions(sourceWidth, sourceHeight);

  const float2 uv    = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float2 texel = 1.0f / float2(sourceWidth, sourceHeight);

  // 2x2 box of the source: the pyramid starts at half the scene resolution.
  float3 color  = 0.0f;
  float  weight = 0.0f;
  for (uint tapY = 0; tapY < 2; ++tapY)
  {
    for (uint tapX = 0; tapX < 2; ++tapX)
    {
      const float2 offset    = (float2(tapX, tapY) - 0.5f) * texel;
      const float3 tap       = clampSource(applyBrightThreshold(g_sceneColor.Sample(g_linearClampSampler, uv + offset).rgb));
      const float  tapWeight = luminanceWeight(tap);
      color += tap * tapWeight;
      weight += tapWeight;
    }
  }

  g_bloomOutput[dtid.xy] = float4(color / max(weight, 1e-5f), 1.0f);
}
