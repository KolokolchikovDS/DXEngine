#include "SharedRenderTypes.h"

cbuffer PushConstants : register(b0)
{
  float4x4 projMatrix;
  float4 panelRect; // xy = top-left corner, zw = size (pixels)
};

struct VS_OUT
{
  float4 position : SV_POSITION;
};

[NumThreads(4, 1, 1)]
[OutputTopology("triangle")]
void MS(
    uint gtid : SV_GroupThreadID,
    out indices uint3 outputTriangles[2],
    out vertices VS_OUT outputVertices[4])
{
  SetMeshOutputCounts(4, 2);

  const float2 corners[4] =
  {
    float2(panelRect.x, panelRect.y),
    float2(panelRect.x + panelRect.z, panelRect.y),
    float2(panelRect.x + panelRect.z, panelRect.y + panelRect.w),
    float2(panelRect.x, panelRect.y + panelRect.w),
  };

  outputTriangles[0] = uint3(0, 1, 2);
  outputTriangles[1] = uint3(0, 2, 3);

  outputVertices[gtid].position = mul(float4(corners[gtid], 0.0f, 1.0f), projMatrix);
}

float4 PS(VS_OUT input) : SV_TARGET
{
  return float4(DEBUG_BACKGROUND_COLOR_R, DEBUG_BACKGROUND_COLOR_G, DEBUG_BACKGROUND_COLOR_B, DEBUG_BACKGROUND_ALPHA);
}