#include "SharedRenderTypes.h"
#include "EngineSettings.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_sceneColorTexture : register(t0);
Texture2D<float2> g_motionVectorsTexture : register(t1);
Texture2D<float4> g_upscaledColorTexture : register(t2);
Texture2D<float4> g_sceneNormalsTexture : register(t3);
Texture2D<float> g_ssaoHistoryTexture : register(t4);
Texture2D<float4> g_bloomTexture : register(t5);
Texture2D<float4> g_rtDebugTexture : register(t6);
// The resampled direct lighting, presented texel-for-texel in its debug view: what the resampling
// pass wrote for this pixel, with no screen-space projection on top.
Texture2D<float4> g_rtDiLightingTexture : register(t7);
Texture2D<float> g_rtAOTexture : register(t8);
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
  // Debug-only contrast stretch (pow 4): correct output lives in 0.85-1.0 and
  // reads as plain white without it; the shading path uses the raw value.
  if (g_frameData.renderMode == RENDER_MODE_SSAO)
  {
    // The ray traced path measures the same quantity with rays, and this view is the only place a
    // toggle on it can honestly be judged: the shading multiplies it into the ambient, which in a
    // street of dark facades is a difference the eye loses. No contrast stretch here - the rays
    // report the whole range, not the narrow band above 0.85 that makes the screen space estimate
    // read as plain white without its pow.
    // In the ray traced path the two halves answer two questions at once: the left is the occlusion
    // the traced pass left behind, the right is the flag the shading reads when it decides to use it.
    // A black left with a bright right is a mask of zero; a dim right is a flag that never arrived.
    if (g_frameData.rtDiEnabled != 0)
    {
      // Exactly the value the shading multiplies its ambient by, gather and weight included: a debug
      // view that showed the raw texel would judge the term by a worse image than the one it makes.
      // Keep this in step with rtAmbientOcclusion in DeferredShading.hlsl - same formula, and the two
      // are only allowed to differ in the sampler they name, which is why it is spelled out here.
      uint2 aoSize;
      g_rtAOTexture.GetDimensions(aoSize.x, aoSize.y);
      const float2 aoTexel = 1.0f / float2(aoSize);
      float traced = 0.0f;
      for (int dy = -1; dy <= 1; ++dy)
      {
        for (int dx = -1; dx <= 1; ++dx)
          traced += g_rtAOTexture.SampleLevel(g_linearSampler, input.uv + float2(dx, dy) * aoTexel, 0.0f);
      }
      traced *= 1.0f / 9.0f;
      traced = lerp(1.0f, traced, RT_AO_WEIGHT);
      const float flag   = g_frameData.rtAOEnabled != 0 ? 1.0f : 0.2f;
      const float shown  = input.uv.x < 0.5f ? traced : flag;
      return float4(shown, shown, shown, 1.0f);
    }

    float ssao = g_ssaoHistoryTexture.Sample(g_linearSampler, input.uv);
    ssao = pow(saturate(ssao), 4.0f);
    return float4(ssao, ssao, ssao, 1.0f);
  }

  // Normal render target debug view: packed view-space normals as color.
  if (g_frameData.renderMode == RENDER_MODE_NORMALS_RT)
  {
    float3 packedNormal = g_sceneNormalsTexture.Sample(g_linearSampler, input.uv).rgb;
    return float4(packedNormal, 1.0f);
  }

  // Ray tracing debug view and the G-buffer presentation: both are linear HDR and already display
  // referred, so they go through unchanged.
  if (g_frameData.renderMode == RENDER_MODE_RT_DEBUG ||
      (g_frameData.renderMode >= RENDER_MODE_GBUFFER_NORMAL && g_frameData.renderMode <= RENDER_MODE_GBUFFER_MATERIAL))
  {
    return float4(g_rtDebugTexture.Sample(g_linearSampler, input.uv).rgb, 1.0f);
  }

  // Resampled direct lighting as it stands in its target: one texel per render pixel, no projection,
  // no tonemap. A camera-lagging copy visible here lives in the resampling pass itself; a clean
  // target here with a ghosted lit mode moves the blame to the projection lookup of the shading.
  if (g_frameData.renderMode == RENDER_MODE_RTDI)
  {
    return float4(g_rtDiLightingTexture.Sample(g_linearSampler, input.uv).rgb, 1.0f);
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

    // The bloom pyramid joins the scene before the curve, so its own above-one range is tonemapped
    // along with what it surrounds.
    sceneColor.rgb += g_bloomTexture.SampleLevel(g_linearSampler, input.uv, 0.0f).rgb * BLOOM_INTENSITY;
    sceneColor.rgb = applyTonemap(sceneColor.rgb * TONEMAP_EXPOSURE);
  }

  return float4(sceneColor.rgb, 1.0f);
}