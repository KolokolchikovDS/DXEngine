
#include "SharedRenderTypes.h"

static const uint CONVEX = 1;
static const uint CONCAVE = 2;

struct GlyphletInfo
{
    unsigned int vertexStartIndex;
    unsigned int triangleStartIndex;
    unsigned int vertexCount;
    unsigned int primitiveCount;
};

StructuredBuffer<float2> vertexBuffer : register(t0);
StructuredBuffer<uint3> indexBuffer : register(t1);
StructuredBuffer<uint> perPrimitiveBuffer : register(t2);
StructuredBuffer<GlyphletInfo> glyphletBuffer : register(t3);

struct CharacterRenderInfo
{
    float2 pos;
    float scale;
    uint character;
};

StructuredBuffer<CharacterRenderInfo> textToRender : register(t4);

cbuffer PushConstants : register(b0)
{
    float4x4 projMatrix;
};


struct VertOut
{
    float4 position : SV_POSITION;
};

struct PrimOut
{
    uint triangleType : BLENDINDICES0;
};

struct PixelIn
{
    float4 position : SV_POSITION;
    sample float3 bary : SV_BARYCENTRICS;
    uint triangleType : BLENDINDICES0;
};

[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 outputTriangles[128],
    out vertices VertOut outputVertices[128],
    out primitives PrimOut outputPrimAttr[128])
{
    const uint glyphIndex = textToRender[gid].character;
    const GlyphletInfo glyphletInfo = glyphletBuffer[glyphIndex];
    
    SetMeshOutputCounts(glyphletInfo.vertexCount, glyphletInfo.primitiveCount);

    if (gtid < glyphletInfo.primitiveCount)
    {
      outputTriangles[gtid]             = indexBuffer[glyphletInfo.triangleStartIndex + gtid];
      outputPrimAttr[gtid].triangleType = perPrimitiveBuffer[glyphletInfo.triangleStartIndex + gtid];
    }
    if (gtid < glyphletInfo.vertexCount)
    {
        float2 position = textToRender[gid].pos + vertexBuffer[glyphletInfo.vertexStartIndex + gtid] * textToRender[gid].scale;
        outputVertices[gtid].position = mul(float4(position, 0.0f, 1.0f), projMatrix);
    }
}

float2 computeUV(const float3 bary)
{
    const float uCoord = bary.x * 0 + bary.y * 0.5f + bary.z * 1;
    const float vCoord = bary.x * 0 + bary.y * 0.0f + bary.z * 1;
    return float2(uCoord, vCoord);
}

float computeQuadraticBezierFunction(const float2 uv)
{
    return uv.x * uv.x - uv.y;
}

float4 PS(PixelIn input) : SV_TARGET
{
  const uint   triangleType = input.triangleType;
  const float2 uv = computeUV(input.bary);
  const float  bezierValue = computeQuadraticBezierFunction(uv);

  if (((triangleType == CONVEX) && (bezierValue > 0.0f)) || ((triangleType == CONCAVE) && (bezierValue < 0.0f)))
  {
    discard;
  }

  return float4(DEBUG_TEXT_COLOR_R, DEBUG_TEXT_COLOR_G, DEBUG_TEXT_COLOR_B, 1.0f);
}