#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>
#include <Include/Environment.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_prefilterMip;
  uint g_prefilterPadding;
}

TextureCube<float4> g_environmentBase : register(t0);
SamplerState g_linearWrapSampler : register(s0);
RWTexture2DArray<float4> g_environmentRadiance : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width = 0;
  uint height = 0;
  uint faces = 0;
  g_environmentRadiance.GetDimensions(width, height, faces);
  if (dtid.x >= width || dtid.y >= height || dtid.z >= faces)
    return;

  const float roughness = float(g_prefilterMip) / float(ENVIRONMENT_CUBE_MIPS - 1);

  // The source base cube is sunless by construction (EnvironmentCube): with only
  // ENVIRONMENT_PREFILTER_SAMPLES taps the ~1e5x sun disk would bake fireflies here.

  const float2 faceUv = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float3 normal = cubeFaceDirection(dtid.z, faceUv);

  float3 prefiltered = 0.0f;
  float totalWeight = 0.0f;

  for (uint sampleIndex = 0; sampleIndex < ENVIRONMENT_PREFILTER_SAMPLES; ++sampleIndex)
  {
    const float3 halfVector = importanceSampleGgx(hammersley(sampleIndex, ENVIRONMENT_PREFILTER_SAMPLES), normal, roughness);
    const float3 lightDirection = normalize(2.0f * dot(normal, halfVector) * halfVector - normal);
    const float nDotL = saturate(dot(normal, lightDirection));

    if (nDotL > 0.0f)
    {
      prefiltered += g_environmentBase.SampleLevel(g_linearWrapSampler, lightDirection, 0.0f).rgb * nDotL;
      totalWeight += nDotL;
    }
  }

  g_environmentRadiance[dtid] = float4(prefiltered / max(totalWeight, 1e-5f), 1.0f);
}
