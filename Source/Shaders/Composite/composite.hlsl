#include "SharedRenderTypes.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_textTexture : register(t0);
StructuredBuffer<float> g_hzbCurr : register(t1);
StructuredBuffer<float> g_hzbPrev : register(t2);
SamplerState g_linearSampler : register(s0);

struct PixelIn
{
  float4 pos : SV_Position;
  float2 uv : TEXCOORD0;
};

PixelIn VS(uint vID : SV_VertexID)
{
  PixelIn output;
  output.uv = float2((vID << 1) & 2, vID & 2);
  output.pos = float4(output.uv * float2(2, -2) + float2(-1, 1), 0, 1);
  return output;
}

float4 PS(PixelIn input) : SV_Target
{
  if (g_frameData.renderMode == RENDER_MODE_HZB_DEBUG)
  {
    // Present the HZB level 0 instead of the scene. The pyramid stores the reversed depth
    // (1 = near, 0 = far); the fully opaque output replaces the backbuffer through the
    // composite's alpha blend.
    const uint width  = uint(g_frameData.hzbResolution.x);
    const uint height = uint(g_frameData.hzbResolution.y);
    const uint x      = min(uint(input.uv.x * width), width - 1u);
    const uint y      = min(uint(input.uv.y * height), height - 1u);
    const uint idx    = y * width + x;

    // HzbPrev holds the final frame's pyramid (the frozen camera's in the culling preview) and
    // is always up to date while occlusion is enabled; HzbCurr is rebuilt every frame even with
    // occlusion disabled, so it serves as the fallback.
    float reversedDepth;
    if ((g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0 ||
        (g_frameData.cullingFlags & CULL_FLAG_GPU_OCCLUSION_HZB) != 0)
      reversedDepth = g_hzbPrev[idx];
    else
      reversedDepth = g_hzbCurr[idx];

    // Perspective depth compresses almost all geometry into a thin band next to the far plane
    // (reversed depth ~1e-4..1e-2 for typical distances), so a linear ramp is unreadable. The
    // logarithmic mapping spreads the distance over the red ramp: black at the far plane,
    // bright red close to the camera.
    const float zfOverZn = max(g_frameData.camera.proj[2][2] / (g_frameData.camera.proj[2][2] - 1.0f), 1.0f);
    const float t = log2(1.0f + reversedDepth * zfOverZn) / log2(1.0f + zfOverZn);

    const float maxRedIntensity = 0.6f; // keep the ramp readable without the red burning out
    return float4(t * maxRedIntensity, 0.0f, 0.0f, 1.0f);
  }

  float4 color = g_textTexture.Sample(g_linearSampler, input.uv);

  color.a = pow(color.a, 1.0 / DEBUG_TEXT_GAMMA);

  return color;
}