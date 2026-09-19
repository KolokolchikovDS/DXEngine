#include <Include/Clouds.hlsli>

// Weather map: the fields that describe the weather rather than a single cloud - how much of the
// sky is covered (red), which kind of cloud the coverage grows into (green) and the coverage
// again at a much finer scale (blue). The march reads them per column and shapes the density of
// the layer with them, so one map spans a whole landscape.
static const uint c_coverageFrequency  = 4;
static const uint c_typeFrequency      = 3;
static const uint c_variationFrequency = 16;

RWTexture2D<float4> g_cloudWeatherMap : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_cloudWeatherMap.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  // A fixed position on the third axis samples a slice of the same noise the cubes are made of.
  const float3 position = float3((float2(dispatchThreadId.xy) + 0.5f) / float2(width, height), 0.5f);

  float4 weather;
  weather.r = cloudPerlinFbm(position, c_coverageFrequency, 4);
  weather.g = cloudPerlinFbm(position, c_typeFrequency, 3);
  weather.b = cloudWorleyFbm(position, c_variationFrequency);
  weather.a = 1.0f;
  g_cloudWeatherMap[dispatchThreadId.xy] = weather;
}
