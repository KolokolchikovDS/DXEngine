#include "SharedRenderTypes.h"

cbuffer PushConstants : register(b0)
{
  float4x4 g_projMatrix;
  float4 g_panelRect; // xy = top-left corner, zw = size (pixels)
};

struct VertOut
{
  float4 position : SV_POSITION;
};

[numthreads(4, 1, 1)]
[outputtopology("triangle")]
void MS(
    uint gtid : SV_GroupThreadID,
    out indices uint3 outputTriangles[2],
    out vertices VertOut outputVertices[4])
{
  SetMeshOutputCounts(4, 2);

  const float2 corners[4] =
  {
    float2(g_panelRect.x, g_panelRect.y),
    float2(g_panelRect.x + g_panelRect.z, g_panelRect.y),
    float2(g_panelRect.x + g_panelRect.z, g_panelRect.y + g_panelRect.w),
    float2(g_panelRect.x, g_panelRect.y + g_panelRect.w),
  };

  outputTriangles[0] = uint3(0, 1, 2);
  outputTriangles[1] = uint3(0, 2, 3);

  outputVertices[gtid].position = mul(float4(corners[gtid], 0.0f, 1.0f), g_projMatrix);
}

float4 PS(VertOut input) : SV_TARGET
{
  return float4(DEBUG_BACKGROUND_COLOR_R, DEBUG_BACKGROUND_COLOR_G, DEBUG_BACKGROUND_COLOR_B, DEBUG_BACKGROUND_ALPHA);
}