// The occlusion mask, denoised and accumulated over time - the same shape the screen space estimate
// uses, because it is the shape that makes an occlusion term steady: a five by five bilateral that
// smooths within one frame, and a history reprojected through the previous view-projection that carries
// the rest across frames.
//
// Without the history the term is rebuilt from nothing every frame, and a screen space quantity that
// noisy, handed to an upscaler that reprojects the frame, reads as trails behind moving geometry. With
// it the same surface keeps its own value: the rays of the current frame are a correction, not the
// whole answer.
//
// Two guards keep the history honest. A tap whose stored depth disagrees with this texel's belongs to a
// surface that is no longer here - a disocclusion - and is dropped. A tap that agrees is clamped to the
// range this frame's own neighbourhood shows, so a value the current frame cannot produce cannot
// survive in it.
#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

#include "Include/Octahedral.hlsli"

// The camera helper (the far plane position of a screen ray) comes with the atmosphere header, as the
// traced passes take it.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float>  g_aoRaw                : register(t0);
Texture2D<float4> g_gBufferNormalTangent : register(t1);
Texture2D<float>  g_sceneDepth           : register(t2);
Texture2D<float2> g_aoHistory            : register(t3); // r = occlusion, g = the view depth it was made at

SamplerState g_linearClampSampler : register(s0);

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

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float2 uv             = (float2(pixel) + 0.5f) / (float2(size) * 2.0f);
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
  const float3 viewForward    = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);

  const float projectionA = g_frameData.renderCamera.proj[2][2];
  const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;
  const float viewDepth   = nearPlane / max(1.0f - depth / projectionA, 1.0e-6f);
  const float3 positionW  = cameraPosition + rayDirection * (viewDepth / max(dot(rayDirection, viewForward), 1.0e-3f));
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

  float ao = weightSum > 0.0f ? sum / weightSum : g_aoRaw[halfPixel];

  // The previous frame's value for this surface, found where the camera has moved since.
  const float4 prevClip = mul(float4(positionW, 1.0f), g_frameData.prevRenderViewProj);
  if (prevClip.w > 0.0f)
  {
    const float2 prevNdc = prevClip.xy / prevClip.w;
    const float2 prevUv  = float2(prevNdc.x * 0.5f + 0.5f, 0.5f - prevNdc.y * 0.5f);

    if (all(prevUv >= 0.0f) && all(prevUv <= 1.0f))
    {
      const float2 history = g_aoHistory.SampleLevel(g_linearClampSampler, prevUv, 0.0f);

      if (abs(history.g - viewDepth) < 0.03f * viewDepth)
      {
        float lo = 1.0f;
        float hi = 0.0f;
        for (int dy = -1; dy <= 1; ++dy)
        {
          for (int dx = -1; dx <= 1; ++dx)
          {
            const int2 tap = clamp(int2(halfPixel) + int2(dx, dy), int2(0, 0), int2(size) - 1);
            lo = min(lo, g_aoRaw[tap]);
            hi = max(hi, g_aoRaw[tap]);
          }
        }

        ao = lerp(ao, clamp(history.r, lo, hi), RT_AO_HISTORY);
      }
    }
  }

  g_aoOut[halfPixel] = ao;
}
