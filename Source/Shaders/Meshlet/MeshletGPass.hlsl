#include "SharedRenderTypes.h"

StructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(t0);
StructuredBuffer<VisibleInstance> g_visibleInstances : register(t1);
StructuredBuffer<InstanceData> g_instanceData : register(t2);
StructuredBuffer<Vertex> g_vertexes : register(t3);
StructuredBuffer<Meshlet> g_meshlets : register(t4);
StructuredBuffer<uint> g_meshletVertices : register(t5);
StructuredBuffer<uint> g_meshletTriangles : register(t6);
ByteAddressBuffer g_frameCounters : register(t7); 

struct MeshOutput
{
  float4 posH : SV_POSITION;
  float3 color : COLOR;
};


[outputtopology("triangle")]
[numthreads(128, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint3 gid : SV_GroupID,
    out indices uint3 triangles[124],
    out vertices MeshOutput vertices[64])
{
  uint linearMeshletIdx = gid.y * MS_GROUP_X + gid.x;
  
  uint visibleMeshletCount = g_frameCounters.Load(VISIBLE_MESHLETS_COUNTER_OFFSET);
  if (linearMeshletIdx >= visibleMeshletCount)
    return;

  MeshletRenderItem meshletRi = g_meshletRenderItems[linearMeshletIdx];

  VisibleInstance visibleInstance = g_visibleInstances[meshletRi.instanceIdx];
  float4x4 instanceMvp            = g_instanceData[visibleInstance.globalInstanceIdx].mvp;
  uint globalMeshletIdx           = visibleInstance.meshletOffset + meshletRi.meshletLocalIdx;

  Meshlet meshlet = g_meshlets[globalMeshletIdx];
  
  SetMeshOutputCounts(meshlet.vertexCount, meshlet.triangleCount);
  
  if (gtid < meshlet.triangleCount)
  {
    uint packed     = g_meshletTriangles[meshlet.triangleOffset + gtid];
    uint vIdx0      = (packed >> 0) & 0xFF;
    uint vIdx1      = (packed >> 8) & 0xFF;
    uint vIdx2      = (packed >> 16) & 0xFF;
    triangles[gtid] = uint3(vIdx0, vIdx1, vIdx2);
  }

  if (gtid < meshlet.vertexCount)
  {
    uint vertexIndex = meshlet.vertexOffset + gtid;
    vertexIndex      = g_meshletVertices[vertexIndex];
    Vertex vertex    = g_vertexes[vertexIndex];
    float3 vPos      = float3(vertex.x, vertex.y, vertex.z);

    vertices[gtid].posH = mul(float4(vPos, 1.0), instanceMvp);

    float3 color = float3(
        float(globalMeshletIdx & 1),
        float(globalMeshletIdx & 3) / 4.0f,
        float(globalMeshletIdx & 7) / 8.0f);
    vertices[gtid].color = color;
  }
}

float4 PS(MeshOutput input) : SV_TARGET
{
  return float4(input.color, 1);
}