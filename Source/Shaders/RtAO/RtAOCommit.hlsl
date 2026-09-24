// The history the next frame's denoise reprojects into, written as its own step rather than by the
// denoise pass itself: a pass cannot read the history it writes, and the denoise reads it. It stores the
// occlusion together with the view depth it was measured at, which is what lets the next frame tell a
// surface that stayed put from one the camera has just revealed.
#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float> g_aoDenoised : register(t0);
Texture2D<float> g_sceneDepth : register(t1);

RWTexture2D<float2> g_history : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const uint2 halfPixel = dispatchThreadId.xy;

  uint2 size;
  g_history.GetDimensions(size.x, size.y);
  if (halfPixel.x >= size.x || halfPixel.y >= size.y)
    return;

  const float depth = g_sceneDepth.Load(int3(halfPixel * 2u, 0));

  const float projectionA = g_frameData.renderCamera.proj[2][2];
  const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;

  // Far out for the sky, so that a history texel written there is never mistaken for a surface's.
  const float viewDepth = depth >= 1.0f ? 1.0e6f : nearPlane / max(1.0f - depth / projectionA, 1.0e-6f);

  g_history[halfPixel] = float2(g_aoDenoised[halfPixel], viewDepth);
}
