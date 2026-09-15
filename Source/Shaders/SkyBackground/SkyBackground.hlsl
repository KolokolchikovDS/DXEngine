#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>
#include <Include/Environment.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

TextureCube<float4> g_environmentRadiance : register(t0);
SamplerState g_linearClampSampler : register(s0);

struct SkyOutput
{
  float4 position : SV_POSITION;
  float3 farCorner : TEXCOORD0;
};

// Fullscreen triangle at the far plane. Frustum corners: 4 = top-left, 5 = bottom-left,
// 6 = bottom-right, 7 = top-right; the far plane is planar, so interpolating the world
// space corners gives the exact direction for every pixel.
SkyOutput VS(uint vertexId : SV_VertexID)
{
  const float2 uv   = float2((vertexId << 1) & 2, vertexId & 2);
  const float2 clip = uv * 2.0f - 1.0f;

  const uint cornerIndex = vertexId == 0 ? 5u : (vertexId == 1 ? 6u : 4u);

  SkyOutput output;
  output.position  = float4(clip, 1.0f, 1.0f);
  output.farCorner = g_frameData.renderCamera.frustum.corners[cornerIndex].xyz;
  return output;
}

float4 PS(SkyOutput input) : SV_TARGET
{
  // Debug views and the night look keep the flat background they had before.
  if (g_frameData.renderMode != RENDER_MODE_LIT || g_frameData.environmentEnabled == 0)
    discard;

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 direction      = normalize(input.farCorner - cameraPosition);
  const float3 color          = g_environmentRadiance.SampleLevel(g_linearClampSampler, rotateEnvironmentDirection(direction), 0.0f).rgb;

  return float4(color * ENVIRONMENT_SKY_INTENSITY, 1.0f);
}
