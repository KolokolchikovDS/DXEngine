#include <Include/Clouds.hlsli>

// Base shape cube of the cloud noise: the gradient noise in red, the cell noise fbm in green, blue
// and alpha. The march carves the cell octaves into the gradient field to build a billow, and the
// height of the sample picks which octave does the carving, so the whole vertical structure of a
// cloud comes out of a single texture fetch.
static const uint c_shapeFrequency = 4;

RWTexture3D<float4> g_cloudNoiseShape : register(u0);

[numthreads(4, 4, 4)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  uint depth  = 0;
  g_cloudNoiseShape.GetDimensions(width, height, depth);
  if (any(dispatchThreadId >= uint3(width, height, depth)))
    return;

  // Texel centres of the unit cube the noise is defined on.
  const float3 position = (float3(dispatchThreadId) + 0.5f) / float(width);

  float4 noise;
  noise.r = cloudPerlinFbm(position, c_shapeFrequency, 4);
  noise.g = cloudWorleyFbm(position, c_shapeFrequency);
  noise.b = cloudWorleyFbm(position, c_shapeFrequency * 2);
  noise.a = cloudWorleyFbm(position, c_shapeFrequency * 4);
  g_cloudNoiseShape[dispatchThreadId] = noise;
}
