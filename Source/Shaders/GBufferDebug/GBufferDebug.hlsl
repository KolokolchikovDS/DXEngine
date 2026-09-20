#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "Include/Octahedral.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_gBufferUV : register(t0);
Texture2D<float4> g_gBufferNormalTangent : register(t1);
Texture2D<uint> g_gBufferMaterial : register(t2);
Texture2D<float> g_sceneDepth : register(t3);

RWTexture2D<float4> g_rtDebug : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const uint2 pixel = dispatchThreadId.xy;
  if (any(pixel >= (uint2)g_frameData.resolution))
    return;

  // Only where the geometry pass stored a surface: the depth is the same test the deferred shading
  // pass uses to leave what the sky drew alone.
  const float depth = g_sceneDepth.Load(int3(pixel, 0));
  float3 color      = 0.0f;
  if (depth < 1.0f)
  {
    if (g_frameData.renderMode == RENDER_MODE_GBUFFER_NORMAL)
    {
      const float3 normal = decodeOctahedral(g_gBufferNormalTangent.Load(int3(pixel, 0)).xy);
      color               = normal * 0.5f + 0.5f;
    }
    else if (g_frameData.renderMode == RENDER_MODE_GBUFFER_UV)
    {
      const float2 uv = g_gBufferUV.Load(int3(pixel, 0)).xy;
      color           = float3(frac(uv), 0.0f);
    }
    else
    {
      // One stable color per material: neighbouring indices land far apart in the hue.
      const uint material = g_gBufferMaterial.Load(int3(pixel, 0)) & 0xFFFF;
      color               = float3(frac(material * 0.618034f), frac(material * 0.381966f), frac(material * 0.127f));
    }
  }

  g_rtDebug[pixel] = float4(color, 1.0f);
}
