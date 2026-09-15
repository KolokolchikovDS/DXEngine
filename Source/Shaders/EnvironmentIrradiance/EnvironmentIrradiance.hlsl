#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>
#include <Include/Environment.hlsli>

TextureCube<float4> g_environmentBase : register(t0);
SamplerState g_linearWrapSampler : register(s0);
RWTexture2DArray<float4> g_environmentIrradiance : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width = 0;
  uint height = 0;
  uint faces = 0;
  g_environmentIrradiance.GetDimensions(width, height, faces);
  if (dtid.x >= width || dtid.y >= height || dtid.z >= faces)
    return;

  const float2 faceUv = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float3 normal = cubeFaceDirection(dtid.z, faceUv);

  const float3 up = abs(normal.y) < 0.999f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);
  const float3 right = normalize(cross(up, normal));
  const float3 bitangent = cross(normal, right);

  float3 irradiance = 0.0f;
  float sampleCount = 0.0f;

  const float sampleDelta = 0.1f;
  for (float phi = 0.0f; phi < 2.0f * c_pi; phi += sampleDelta)
  {
    for (float theta = 0.0f; theta < 0.5f * c_pi; theta += sampleDelta)
    {
      const float3 tangentSample = float3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
      const float3 direction = right * tangentSample.x + bitangent * tangentSample.y + normal * tangentSample.z;
      irradiance += g_environmentBase.SampleLevel(g_linearWrapSampler, direction, 0.0f).rgb * cos(theta) * sin(theta);
      sampleCount += 1.0f;
    }
  }

  g_environmentIrradiance[dtid] = float4(c_pi * irradiance / max(sampleCount, 1.0f), 1.0f);
}
