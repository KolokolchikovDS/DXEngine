#include "SharedRenderTypes.h"

#define GROUP_SIZE 64

cbuffer PushConstants : register(b0)
{
  DebugLinesCount g_count;
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

StructuredBuffer<DebugLineRenderItem> g_lines : register(t0);

struct VertOut
{
  float4 position : SV_POSITION;
  float4 color : COLOR;
};

struct PixelIn
{
  float4 position : SV_POSITION;
  float4 color : COLOR;
};

[NumThreads(GROUP_SIZE, 1, 1)]
[OutputTopology("triangle")]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[GROUP_SIZE * 2],
    out vertices VertOut outputVertices[GROUP_SIZE * 4]
    )
{
  uint globalIndex = gid * GROUP_SIZE + gtid;
  bool isValid     = globalIndex < g_count.value;

  uint linesInGroup = 0;
  
  if ((gid + 1) * GROUP_SIZE <= g_count.value)
    linesInGroup = GROUP_SIZE;
  else
    linesInGroup = g_count.value - (gid * GROUP_SIZE);
  
  SetMeshOutputCounts(linesInGroup * 4, linesInGroup * 2);
  
  CameraData camera = g_frameData.renderCamera;
  if (isValid)
  {
    DebugLineRenderItem lineItem = g_lines[globalIndex];
    
    float3 lineVec       = lineItem.end - lineItem.start;
    float3 lineDirection = normalize(lineVec);
    float3 lineToCamera  = normalize(lineItem.start - camera.frustum.cone.tip);
    float3 sideLineVec   = cross(lineDirection, lineToCamera);

    float3 p0 = lineItem.start + sideLineVec * lineItem.thickness;
    float3 p1 = lineItem.start - sideLineVec * lineItem.thickness;
    float3 p2 = lineItem.end + sideLineVec * lineItem.thickness;
    float3 p3 = lineItem.end - sideLineVec * lineItem.thickness;
    
    uint packedColor  = lineItem.color;
    float red         = float((packedColor >> 24) & 0xFF) / 255.0f;
    float green       = float((packedColor >> 16) & 0xFF) / 255.0f;
    float blue        = float((packedColor >> 8) & 0xFF) / 255.0f;
    float alpha       = float((packedColor >> 0) & 0xFF) / 255.0f;
    float4 finalColor = float4(red, green, blue, alpha);
    
    uint vBase = gtid * 4;

    outputVertices[vBase + 0].position = mul(float4(p0, 1.0f), camera.viewProj);
    outputVertices[vBase + 0].color    = finalColor;

    outputVertices[vBase + 1].position = mul(float4(p1, 1.0f), camera.viewProj);
    outputVertices[vBase + 1].color    = finalColor;

    outputVertices[vBase + 2].position = mul(float4(p2, 1.0f), camera.viewProj);
    outputVertices[vBase + 2].color    = finalColor;

    outputVertices[vBase + 3].position = mul(float4(p3, 1.0f), camera.viewProj);
    outputVertices[vBase + 3].color    = finalColor;
    
    uint tBase = gtid * 2;
    outputTriangles[tBase + 0] = uint3(vBase + 0, vBase + 2, vBase + 3);
    outputTriangles[tBase + 1] = uint3(vBase + 0, vBase + 3, vBase + 1);
  }
}

struct PSOutput
{
  float4 color : SV_TARGET0;
  float2 motionVector : SV_TARGET1;
  float4 normal : SV_TARGET2;
};

PSOutput PS(PixelIn input)
{
  PSOutput output;
  output.color        = input.color;
  output.motionVector = 0.0f;
  output.normal       = float4(0.5f, 0.5f, 1.0f, 1.0f);
  return output;
}