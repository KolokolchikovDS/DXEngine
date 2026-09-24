// The occlusion mask, denoised. Sixteen short rays a texel still carry the quantisation of sixteen
// steps, and the shading multiplies the ambient by this term - so what reads as grain here is grain
// over the whole indirect light, and at half resolution it also crawls under the upscaler's
// reprojection, which is what makes it look like the texture lags the camera.
//
// A five by five bilateral: each neighbour weighted by how far its view depth is from this texel's and
// by how much its normal agrees with this texel's, so a surface is smoothed without mixing in whatever
// stands behind or beside it. That is the whole difference between this and a blur.
#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

#include "Include/Octahedral.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float>  g_aoRaw                : register(t0);
Texture2D<float4> g_gBufferNormalTangent : register(t1);
Texture2D<float>  g_sceneDepth           : register(t2);

RWTexture2D<float> g_aoOut : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const uint2 halfPixel = dispatchThreadId.xy;

  uint2 size;
  g_aoOut.GetDimensions(size.x, size.y);
  if (halfPixel.x >= size.x || halfPixel.y >= size.y)
    return;

  const uint2 pixel = halfPixel * 2u;

  const float depth = g_sceneDepth.Load(int3(pixel, 0));
  if (depth >= 1.0f)
  {
    // Sky: nothing occluded it and there is no surface to smooth.
    g_aoOut[halfPixel] = 1.0f;
    return;
  }

  const float projectionA = g_frameData.renderCamera.proj[2][2];
  const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;
  const float viewDepth   = nearPlane / max(1.0f - depth / projectionA, 1.0e-6f);
  const float3 normalW    = decodeOctahedral(g_gBufferNormalTangent.Load(int3(pixel, 0)).xy);

  float sum       = 0.0f;
  float weightSum = 0.0f;
  for (int dy = -2; dy <= 2; ++dy)
  {
    for (int dx = -2; dx <= 2; ++dx)
    {
      const int2 tap      = clamp(int2(halfPixel) + int2(dx, dy), int2(0, 0), int2(size) - 1);
      const int3 tapPixel = int3(tap * 2, 0);

      const float  tapDepth  = g_sceneDepth.Load(tapPixel);
      const float  tapView   = nearPlane / max(1.0f - tapDepth / projectionA, 1.0e-6f);
      const float3 tapNormal = decodeOctahedral(g_gBufferNormalTangent.Load(tapPixel).xy);

      // Depth first: a neighbour one part in ten further away belongs to something else. The normal
      // then separates surfaces that touch but face differently - a skirting board against a wall.
      const float depthWeight  = saturate(1.0f - abs(tapView - viewDepth) / (0.1f * viewDepth));
      const float normalWeight = pow(saturate(dot(tapNormal, normalW)), 8.0f);

      sum       += g_aoRaw[tap] * depthWeight * normalWeight;
      weightSum += depthWeight * normalWeight;
    }
  }

  g_aoOut[halfPixel] = weightSum > 0.0f ? sum / weightSum : g_aoRaw[halfPixel];
}
