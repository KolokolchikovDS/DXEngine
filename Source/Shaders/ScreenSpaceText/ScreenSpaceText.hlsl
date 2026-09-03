#include "SharedRenderTypes.h"

static const uint CONVEX = 1;
static const uint CONCAVE = 2;

struct GlyphletInfo
{
  uint vertexStartIndex;
  uint triangleStartIndex;
  uint vertexCount;
  uint primitiveCount;
};

StructuredBuffer<float2> g_vertexBuffer : register(t0);
StructuredBuffer<uint3> g_indexBuffer : register(t1);
StructuredBuffer<uint> g_perPrimitiveBuffer : register(t2);
StructuredBuffer<GlyphletInfo> g_glyphletBuffer : register(t3);

struct CharacterRenderInfo
{
  float2 pos;
  float scale;
  uint character; // first glyphlet index
  uint glyphletCount;
};

StructuredBuffer<CharacterRenderInfo> g_textToRender : register(t4);
StructuredBuffer<TextGroupMapping> g_groupMap : register(t5);

cbuffer PushConstants : register(b0)
{
  float4x4 g_projMatrix;
  float4 g_panelRect;
  uint g_glyphCount;  // number of characters in the queue
  uint g_totalGroups; // number of mesh-shader groups (group map size)
  uint g_padding0;
  uint g_padding1;
};

struct TextPayload
{
  uint dummy;
};

groupshared TextPayload g_textPayload;
groupshared uint s_totalGroups;

[numthreads(128, 1, 1)]
void AS(uint gtid : SV_GroupThreadID)
{
  s_totalGroups = 0;
  GroupMemoryBarrierWithGroupSync();

  for (uint characterIndex = gtid; characterIndex < g_glyphCount; characterIndex += 128u)
    InterlockedAdd(s_totalGroups, g_textToRender[characterIndex].glyphletCount);

  GroupMemoryBarrierWithGroupSync();

  DispatchMesh(min(s_totalGroups, min(g_totalGroups, 65535u)), 1, 1, g_textPayload);
}

struct VertOut
{
  float4 position : SV_POSITION;
};

struct PrimOutput
{
  uint triangleType : BLENDINDICES0;
};

struct PixelIn
{
  float4 position : SV_POSITION;
  sample float3 bary : SV_BARYCENTRICS;
  uint triangleType : BLENDINDICES0;
};

[numthreads(128, 1, 1)]
[outputtopology("triangle")]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload TextPayload payload,
    out indices uint3 outputTriangles[128],
    out vertices VertOut outputVertices[128],
    out primitives PrimOutput outputPrimAttr[128])
{
  const TextGroupMapping mapping = g_groupMap[gid];
  const CharacterRenderInfo character = g_textToRender[mapping.characterQueueIndex];
  const GlyphletInfo glyphletInfo = g_glyphletBuffer[mapping.glyphletIndex];

  SetMeshOutputCounts(glyphletInfo.vertexCount, glyphletInfo.primitiveCount);

  if (gtid < glyphletInfo.primitiveCount)
  {
    outputTriangles[gtid]             = g_indexBuffer[glyphletInfo.triangleStartIndex + gtid];
    outputPrimAttr[gtid].triangleType = g_perPrimitiveBuffer[glyphletInfo.triangleStartIndex + gtid];
  }
  if (gtid < glyphletInfo.vertexCount)
  {
    float2 position = character.pos + g_vertexBuffer[glyphletInfo.vertexStartIndex + gtid] * character.scale;
    outputVertices[gtid].position = mul(float4(position, 0.0f, 1.0f), g_projMatrix);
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