#include <Include/Common/Common.hlsli>

struct InstanceData
{
  float4x4 worldMatrix;
};

cbuffer CBFrame : register(b0)
{
  float4x4 g_view;
  float4x4 g_proj;
  float4x4 g_viewProj;
};

cbuffer PushConstants : register(b1)
{
  int g_colorId;
  int g_perInstanceOffset;
  float padding[2];
};


// SRVs
StructuredBuffer<InstanceData>   g_InstanceData   : register(t0);
StructuredBuffer<uint>           g_InstanceInds   : register(t1);

StructuredBuffer<Vertex>         g_Vertices       : register(t2);
StructuredBuffer<Meshlet>        g_Meshlets       : register(t3);
StructuredBuffer<uint>           g_MeshletVerts   : register(t4);
StructuredBuffer<uint>           g_MeshletTris    : register(t5);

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
    const float u = bary.x * 0 + bary.y * 0.5f + bary.z * 1;
    const float v = bary.x * 0 + bary.y * 0.0f + bary.z * 1;
    return float2(u, v);
}

float computeQuadraticBezierFunction(const float2 uv)
{
    return uv.x * uv.x - uv.y;
}

float4 PS(PixelIn p) : SV_TARGET
{
  const uint   t  = p.triangleType;
  const float2 uv = computeUV(p.bary);
  const float  y  = computeQuadraticBezierFunction(uv);

  if (((t == CONVEX) && (y > 0.0f)) || ((t == CONCAVE) && (y < 0.0f)))
  {
    discard;
  }

  return float4(0.0f, 0.0f, 0.0f, 1.0f);
}