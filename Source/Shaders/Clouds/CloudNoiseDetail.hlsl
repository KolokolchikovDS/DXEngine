#include <Include/Clouds.hlsli>

// Detail cube: the cell noise that erodes the cloud edges. It holds no features the base shape
// cube could not express, but it is sampled over a much smaller world tile, so a billow of the
// base noise is a wisp here.
static const uint c_detailFrequency = 4;

RWTexture3D<float4> g_cloudNoiseDetail : register(u0);

[numthreads(4, 4, 4)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  uint depth  = 0;
  g_cloudNoiseDetail.GetDimensions(width, height, depth);
  if (any(dispatchThreadId >= uint3(width, height, depth)))
    return;

  const float3 position = (float3(dispatchThreadId) + 0.5f) / float(width);

  float4 noise;
  noise.r = cloudWorleyFbm(position, c_detailFrequency);
  noise.g = cloudWorleyFbm(position, c_detailFrequency * 2);
  noise.b = cloudWorleyFbm(position, c_detailFrequency * 4);
  noise.a = 1.0f;
  g_cloudNoiseDetail[dispatchThreadId] = noise;
}
