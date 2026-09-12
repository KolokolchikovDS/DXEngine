#include "SharedRenderTypes.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_sceneColorTexture : register(t0);
Texture2D<float2> g_motionVectorsTexture : register(t1);
Texture2D<float4> g_upscaledColorTexture : register(t2);
Texture2D<float4> g_sceneNormalsTexture : register(t3);
Texture2D<float> g_ssaoHistoryTexture : register(t4);
Texture2DArray<float> g_cacaoDepthTexture : register(t5);
Texture2DArray<float4> g_cacaoNormalsTexture : register(t6);
Texture2DArray<float2> g_cacaoAOPingTexture : register(t7);
SamplerState g_linearSampler : register(s0);

struct PixelIn
{
  float4 pos : SV_Position;
  float2 uv : TEXCOORD0;
};

PixelIn VS(uint vID : SV_VertexID)
{
  PixelIn output;
  output.uv  = float2((vID << 1) & 2, vID & 2);
  output.pos = float4(output.uv * float2(2, -2) + float2(-1, 1), 0, 1);
  return output;
}

float acesCurve(float x)
{
  const float a = 2.51f;
  const float b = 0.03f;
  const float c = 2.43f;
  const float d = 0.59f;
  const float e = 0.14f;
  return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

float3 applyTonemap(float3 linearColor)
{
  const float luminance           = dot(linearColor, float3(0.2126f, 0.7152f, 0.0722f));
  const float tonemappedLuminance = acesCurve(luminance);
  return linearColor * (tonemappedLuminance / max(luminance, 1e-6f));
}

float4 PS(PixelIn input) : SV_Target
{
  // The motion vector debug view replaces the scene: direction maps to color, magnitude to
  // brightness, static pixels stay dark.
  if (g_frameData.renderMode == RENDER_MODE_MOTION_VECTORS)
  {
    float2 motion = g_motionVectorsTexture.Sample(g_linearSampler, input.uv).xy;
    float magnitude = length(motion);
    float2 direction = magnitude > 1e-3f ? motion / magnitude : float2(0.0f, 0.0f);
    float3 vizColor  = float3(direction.x * 0.5f + 0.5f, direction.y * 0.5f + 0.5f, 0.0f);
    vizColor *= saturate(magnitude * 0.25f);
    return float4(vizColor, 1.0f);
  }

  // SSAO history debug view: raw occlusion factor as grayscale.
  // Debug-only contrast stretch (pow 4): the legacy backend's correct output
  // lives in 0.85-1.0 and reads as plain white without it; the shading path
  // uses the raw value. CACAO's raw range is wider, so it is shown unstretched.
  if (g_frameData.renderMode == RENDER_MODE_SSAO)
  {
    float ssao = g_ssaoHistoryTexture.Sample(g_linearSampler, input.uv);
    if (g_frameData.aoBackend != AO_BACKEND_CACAO)
      ssao = pow(saturate(ssao), 4.0f);
    return float4(ssao, ssao, ssao, 1.0f);
  }

  // Normal render target debug view: packed view-space normals as color.
  if (g_frameData.renderMode == RENDER_MODE_NORMALS_RT)
  {
    float3 packedNormal = g_sceneNormalsTexture.Sample(g_linearSampler, input.uv).rgb;
    return float4(packedNormal, 1.0f);
  }

  // Temporary CACAO bring-up views (slice 0 of the deinterleaved intermediates).
  if (g_frameData.renderMode == RENDER_MODE_CACAO_DEPTH)
  {
    uint depthWidth  = 0;
    uint depthHeight = 0;
    uint depthSlices = 0;
    g_cacaoDepthTexture.GetDimensions(depthWidth, depthHeight, depthSlices);
    uint2 depthPixel = min(uint2(input.uv * float2(depthWidth, depthHeight)), uint2(depthWidth, depthHeight) - 1);
    float viewZ      = g_cacaoDepthTexture.Load(int4(depthPixel, 0, 0)).x;
    // NaN (broken prepare) reads as red; otherwise brighter = closer.
    if (!(viewZ >= 0.0f))
      return float4(1.0f, 0.0f, 0.0f, 1.0f);
    float depthViz = saturate(1.0f - log2(1.0f + viewZ) / 7.0f);
    return float4(depthViz, depthViz, depthViz, 1.0f);
  }

  if (g_frameData.renderMode == RENDER_MODE_CACAO_NORMALS)
  {
    uint normalWidth  = 0;
    uint normalHeight = 0;
    uint normalSlices = 0;
    g_cacaoNormalsTexture.GetDimensions(normalWidth, normalHeight, normalSlices);
    uint2 normalPixel = min(uint2(input.uv * float2(normalWidth, normalHeight)), uint2(normalWidth, normalHeight) - 1);
    float3 cacaoNormal = g_cacaoNormalsTexture.Load(int4(normalPixel, 0, 0)).xyz;
    return float4(cacaoNormal * 0.5f + 0.5f, 1.0f);
  }

  if (g_frameData.renderMode == RENDER_MODE_CACAO_AO)
  {
    uint aoWidth  = 0;
    uint aoHeight = 0;
    uint aoSlices = 0;
    g_cacaoAOPingTexture.GetDimensions(aoWidth, aoHeight, aoSlices);
    uint2 aoPixel = min(uint2(input.uv * float2(aoWidth, aoHeight)), uint2(aoWidth, aoHeight) - 1);
    float cacaoAO = g_cacaoAOPingTexture.Load(int4(aoPixel, 0, 0)).x;
    return float4(cacaoAO, cacaoAO, cacaoAO, 1.0f);
  }

  float4 sceneColor;
  if (g_frameData.upscalerEnabled)
  {
    // The temporal upscaler owns the display-size color; the background marker (zero alpha)
    // is read from the scene color at the same uv: both targets cover the same view frustum
    // fullscreen, so uvs are resolution-independent and must not be scaled.
    sceneColor   = g_upscaledColorTexture.Sample(g_linearSampler, input.uv);
    sceneColor.a = g_sceneColorTexture.Sample(g_linearSampler, input.uv).a;
  }
  else
  {
    sceneColor = g_sceneColorTexture.Sample(g_linearSampler, input.uv);
  }

  // The debug render modes write display-referred colors straight into the HDR scene target;
  // only the lit/night modes carry linear HDR content that requires the tonemap.
  if (g_frameData.renderMode == RENDER_MODE_LIT || g_frameData.renderMode == RENDER_MODE_NIGHT)
  {
    // The background clears with a zero alpha and stays display white.
    if (sceneColor.a <= 0.0f)
      return float4(1.0f, 1.0f, 1.0f, 1.0f);
    sceneColor.rgb = applyTonemap(sceneColor.rgb * TONEMAP_EXPOSURE);
  }

  return float4(sceneColor.rgb, 1.0f);
}