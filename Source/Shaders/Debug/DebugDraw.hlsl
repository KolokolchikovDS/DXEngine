#include <Include/CommonStructs.hlsli>

#define GROUP_SIZE 64

cbuffer CBFrame : register(b0)
{
  FrameData g_frameData;
};

cbuffer PushConstants : register(b1)
{
  uint dispatchLinesCount;
  float padding[3];
};

struct DebugLineRenderItem
{
  float3 start;
  float thickness;
  float3 end;
  uint color;
};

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
    uint dtid : SV_DispatchThreadID,
    out indices uint3 outputTriangles[GROUP_SIZE * 2],
    out vertices VertOut outputVertices[GROUP_SIZE * 4]
    )
{
  uint globalIndex = gid * GROUP_SIZE + gtid;
  bool isValid     = globalIndex < dispatchLinesCount;

  uint linesInGroup = 0;
  
  if ((gid + 1) * GROUP_SIZE <= dispatchLinesCount)
    linesInGroup = GROUP_SIZE;
  else
    linesInGroup = dispatchLinesCount - (gid * GROUP_SIZE);


  SetMeshOutputCounts(linesInGroup * 4, linesInGroup * 2);

  if (isValid)
  {
    DebugLineRenderItem lineItem = g_lines[globalIndex];
    
    float3 lineVec       = lineItem.end - lineItem.start;
    float3 lineDirection = normalize(lineVec);
    float3 lineToCamera  = normalize(lineItem.start - g_frameData.frustum.cone.tip);
    float3 sideLineVec   = cross(lineDirection, lineToCamera);

    float3 p0 = lineItem.start + sideLineVec * lineItem.thickness;
    float3 p1 = lineItem.start - sideLineVec * lineItem.thickness;
    float3 p2 = lineItem.end + sideLineVec * lineItem.thickness;
    float3 p3 = lineItem.end - sideLineVec * lineItem.thickness;
    
    uint packedColor  = lineItem.color;
    float r           = float((packedColor >> 24) & 0xFF) / 255.0f;
    float g           = float((packedColor >> 16) & 0xFF) / 255.0f;
    float b           = float((packedColor >> 8) & 0xFF) / 255.0f;
    float a           = float((packedColor >> 0) & 0xFF) / 255.0f;
    float4 finalColor = float4(r, g, b, a);
    
    uint vBase = gtid * 4;

    outputVertices[vBase + 0].position = mul(float4(p0, 1.0f), g_frameData.viewProj);
    outputVertices[vBase + 0].color    = finalColor;

    outputVertices[vBase + 1].position = mul(float4(p1, 1.0f), g_frameData.viewProj);
    outputVertices[vBase + 1].color    = finalColor;

    outputVertices[vBase + 2].position = mul(float4(p2, 1.0f), g_frameData.viewProj);
    outputVertices[vBase + 2].color    = finalColor;

    outputVertices[vBase + 3].position = mul(float4(p3, 1.0f), g_frameData.viewProj);
    outputVertices[vBase + 3].color    = finalColor;
    
    uint tBase = gtid * 2;
    outputTriangles[tBase + 0] = uint3(vBase + 0, vBase + 2, vBase + 3);
    outputTriangles[tBase + 1] = uint3(vBase + 0, vBase + 3, vBase + 1);
  }
}

float4 PS(PixelIn p) : SV_TARGET
{
  return p.color;
}