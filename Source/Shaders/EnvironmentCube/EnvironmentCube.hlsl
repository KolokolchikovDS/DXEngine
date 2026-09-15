#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>
#include <Include/Environment.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_environmentSourceIndex;
}

Texture2D g_textures[] : register(t0, space1);
SamplerState g_linearWrapSampler : register(s0);

RWTexture2DArray<float4> g_environmentBase : register(u0);
RWTexture2DArray<float4> g_environmentRadiance : register(u1);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width = 0;
  uint height = 0;
  uint faces = 0;
  g_environmentBase.GetDimensions(width, height, faces);
  if (dtid.x >= width || dtid.y >= height || dtid.z >= faces)
    return;

  const float2 faceUv = (float2(dtid.xy) + 0.5f) / float2(width, height);
  const float3 direction = cubeFaceDirection(dtid.z, faceUv);
  const float4 color = g_textures[g_environmentSourceIndex].SampleLevel(g_linearWrapSampler, equirectUv(direction), 0.0f);

  g_environmentBase[dtid] = color;
  g_environmentRadiance[dtid] = color;
}
