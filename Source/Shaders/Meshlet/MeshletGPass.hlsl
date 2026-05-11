#include "SharedRenderTypes.h"

StructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(t0);
StructuredBuffer<VisibleInstance> g_visibleInstances : register(t1);
StructuredBuffer<InstanceData> g_instanceData : register(t2);
StructuredBuffer<Vertex> g_vertexes : register(t3);
StructuredBuffer<Meshlet> g_meshlets : register(t4);
StructuredBuffer<uint> g_meshletVertices : register(t5);
StructuredBuffer<uint> g_meshletTriangles : register(t6);
StructuredBuffer<MonitorData> g_monitorData : register(t7);
ByteAddressBuffer g_frameCounters : register(t8);


struct MeshOutput
{
  float4 posH : SV_POSITION;
  float3 color : COLOR;
};

struct PrimitiveOutput
{
  bool cull : SV_CullPrimitive;
};

groupshared float3 gs_vertexClip[64];

[outputtopology("triangle")]
[numthreads(128, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint3 gid : SV_GroupID,
    out indices uint3 triangles[124],
    out vertices MeshOutput vertices[64],
    out primitives PrimitiveOutput primitives[124])
{
  uint linearMeshletIdx = gid.y * MS_GROUP_X + gid.x;

  uint visibleMeshletCount = g_frameCounters.Load(VISIBLE_MESHLETS_COUNTER_OFFSET);

  bool isValidMeshlet = true;
  if (linearMeshletIdx >= visibleMeshletCount)
    isValidMeshlet = false;

  MeshletRenderItem meshletRi = g_meshletRenderItems[linearMeshletIdx];

  VisibleInstance visibleInstance = g_visibleInstances[meshletRi.instanceIdx];
  float4x4 instanceMvp            = g_instanceData[visibleInstance.globalInstanceIdx].mvp;
  uint globalMeshletIdx           = visibleInstance.meshletOffset + meshletRi.meshletLocalIdx;

  Meshlet meshlet    = g_meshlets[globalMeshletIdx];
  uint vertexCount   = isValidMeshlet ? meshlet.vertexCount : 0;
  uint triangleCount = isValidMeshlet ? meshlet.triangleCount : 0;
  SetMeshOutputCounts(vertexCount, triangleCount);

  if (gtid < meshlet.vertexCount)
  {
    uint vertexIndex = meshlet.vertexOffset + gtid;
    vertexIndex      = g_meshletVertices[vertexIndex];
    Vertex vertex    = g_vertexes[vertexIndex];
    float3 vPos      = float3(vertex.x, vertex.y, vertex.z);

    float4 clip         = mul(float4(vPos, 1.0), instanceMvp);
    vertices[gtid].posH = clip;

    if (clip.w > 0)
      gs_vertexClip[gtid] = float3((clip.xy / clip.w * 0.5 + float2(0.5f, 0.5f)) * g_monitorData[0].resolution, clip.w);
    else
      gs_vertexClip[gtid] = float3(0, 0, clip.w);


    float3 color = float3(
        float(globalMeshletIdx & 1),
        float(globalMeshletIdx & 3) / 4.0f,
        float(globalMeshletIdx & 7) / 8.0f);
    vertices[gtid].color = color;
  }

  GroupMemoryBarrierWithGroupSync();

  if (gtid < meshlet.triangleCount)
  {
    uint packedTri  = g_meshletTriangles[meshlet.triangleOffset + gtid];
    uint a          = (packedTri >> 0) & 0xFF;
    uint b          = (packedTri >> 8) & 0xFF;
    uint c          = (packedTri >> 16) & 0xFF;
    triangles[gtid] = uint3(a, b, c);

    // primitive cull
    bool culled = false;
    float2 pa   = gs_vertexClip[a].xy, pb = gs_vertexClip[b].xy, pc = gs_vertexClip[c].xy;

    // backface culling + zero-area culling
    float2 eb = pb - pa;
    float2 ec = pc - pa;

    culled = culled || (eb.x * ec.y > eb.y * ec.x);

    // small primitive culling
    float2 bmin  = min(pa, min(pb, pc));
    float2 bmax  = max(pa, max(pb, pc));
    float sbprec = 1.0 / 256.0; // note: this can be set to 1/2^subpixelPrecisionBits

    // note: this is slightly imprecise (doesn't fully match hw behavior and is both too loose and too strict)
    culled = culled || (round(bmin.x - sbprec) == round(bmax.x) || round(bmin.y) == round(bmax.y + sbprec));

    // the computations above are only valid if all vertices are in front of perspective plane
    culled = culled && (gs_vertexClip[a].z > 0 && gs_vertexClip[b].z > 0 && gs_vertexClip[c].z > 0);

    primitives[gtid].cull = culled;
  }
}

float4 PS(MeshOutput input) : SV_TARGET
{
  return float4(input.color, 1);
}