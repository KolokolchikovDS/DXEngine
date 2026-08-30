#include "SharedRenderTypes.h"

Texture2D<float4> g_textTexture : register(t0);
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
  float4 color = g_textTexture.Sample(g_linearSampler, input.uv);

  color.a = pow(color.a, 1.0 / DEBUG_TEXT_GAMMA);

  return color;
}