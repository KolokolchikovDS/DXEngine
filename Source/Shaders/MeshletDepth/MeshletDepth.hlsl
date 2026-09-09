#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_drawListIndex;
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

ByteAddressBuffer g_vertexPos : register(t0);
StructuredBuffer<uint> g_meshletTriangles : register(t1);
StructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(t2);
StructuredBuffer<InstanceMatrices> g_visibleInstanceMatrices : register(t3);
ByteAddressBuffer g_frameCounters : register(t4);

struct MeshOutput
{
  float4 posH : SV_POSITION;
};

float3 loadVertexLocalPos(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 8;

  uint2 packedData = g_vertexPos.Load2(byteOffset);

  return float3(
      f16tof32(packedData.x & 0xFFFF),
      f16tof32(packedData.x >> 16),
      f16tof32(packedData.y & 0xFFFF));
}

uint3 unpackTriangle(uint packedTri)
{
  uint indexA = (packedTri >> 0) & 0xFF;
  uint indexB = (packedTri >> 8) & 0xFF;
  uint indexC = (packedTri >> 16) & 0xFF;
  return uint3(indexA, indexB, indexC);
}

[outputtopology("triangle")]
[numthreads(MAX_MESHLET_TRIANGLES, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint3 gid : SV_GroupID,
    out indices uint3 triangles[MAX_MESHLET_TRIANGLES],
    out vertices MeshOutput vertices[MAX_MESHLET_VERTEXES])
{
  uint linearMeshletIdx    = gid.y * MS_GROUP_X + gid.x;
  uint visibleMeshletCount = g_frameCounters.Load((g_drawListIndex == 0) ? VISIBLE_MESHLETS_COUNTER_OFFSET : VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET);
  bool isValidMeshlet      = linearMeshletIdx < visibleMeshletCount;
  uint clampedMeshletIdx   = isValidMeshlet ? linearMeshletIdx : 0;

  MeshletRenderItem meshletRi = g_meshletRenderItems[clampedMeshletIdx];

  uint vertexCount   = isValidMeshlet ? (meshletRi.packedCounts & 0xFF) : 0;
  uint triangleCount = isValidMeshlet ? ((meshletRi.packedCounts >> 8) & 0xFF) : 0;

  SetMeshOutputCounts(vertexCount, triangleCount);

  // The culling camera (camera 1) drives this depth-only pass so the HZB matches its view.
  float4x4 world    = g_visibleInstanceMatrices[meshletRi.instanceIdx].world;
  float4x4 viewProj = g_frameData.camera.viewProj;

  [flatten] if (gtid < vertexCount)
  {
    float3 vPosL = loadVertexLocalPos(meshletRi.vertexOffset + gtid);
    vertices[gtid].posH = mul(float4(vPosL, 1.0f), mul(world, viewProj));
  }

  [flatten] if (gtid < triangleCount)
  {
    uint triangleIndex = meshletRi.triangleOffset + gtid;
    triangles[gtid]    = unpackTriangle(g_meshletTriangles[triangleIndex]);
  }
}

struct PSOutput
{
  float4 color : SV_TARGET0;
  float2 motionVector : SV_TARGET1;
};

PSOutput PS(MeshOutput input)
{
  PSOutput output;
  output.color        = float4(0.0f, 0.0f, 0.0f, 0.0f);
  output.motionVector = 0.0f;
  return output;
}