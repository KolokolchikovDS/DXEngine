#include <Include/Common/CommonStruct.hlsli>

cbuffer CBFrame : register(b0)
{
  FrameData g_framePass;
};

cbuffer PushConstants : register(b1)
{
  InstancedMeshletPushConstants g_instance;
};

StructuredBuffer<InstanceData> g_instanceData : register(t0);
StructuredBuffer<uint> g_instanceIndices : register(t1);

StructuredBuffer<Vertex> g_vertices : register(t2);
StructuredBuffer<Meshlet> g_meshlets : register(t3);
StructuredBuffer<float4> g_meshletBounds : register(t4);
StructuredBuffer<uint> g_meshletVertices : register(t5);
StructuredBuffer<uint> g_meshletTriangles : register(t6);


struct MeshOutput
{
  float4 posH : SV_POSITION;
  float3 color : COLOR;
};

#define AS_GROUP_SIZE 32

struct Payload
{
  uint instanceIndices[AS_GROUP_SIZE];
  uint meshletIndices[AS_GROUP_SIZE];
};

groupshared Payload s_payload;

[numthreads(AS_GROUP_SIZE, 1, 1)]
void AS(
    uint gtid : SV_GroupThreadID,
    uint dtid : SV_DispatchThreadID,
    uint gid : SV_GroupID
    )
{
  bool visible = false;

  uint instanceIndex = dtid / g_instance.meshletCount;
  uint meshletIndex  = dtid % g_instance.meshletCount;

  if ((instanceIndex < g_instance.instanceCount) && (meshletIndex < g_instance.meshletCount))
  {
    visible                            = true;
    uint slotIdx                       = WavePrefixCountBits(visible);
    s_payload.instanceIndices[slotIdx] = instanceIndex;
    s_payload.meshletIndices[slotIdx]  = meshletIndex;
  }

  uint visibleCount = WaveActiveCountBits(visible);
  DispatchMesh(visibleCount, 1, 1, s_payload);
}


[outputtopology("triangle")]
[numthreads(128, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload Payload    payload,
    out indices uint3      triangles[128],
    out vertices MeshOutput vertices[64])
{
  uint localInstanceIndex = payload.instanceIndices[gid];
  uint localMeshletIndex  = payload.meshletIndices[gid];

  uint globalInstanceIndex = g_instance.instanceOffset + 1 + localInstanceIndex;
  uint globalMeshletIndex  = g_instance.meshletOffset + localMeshletIndex;

  Meshlet m = g_meshlets[globalMeshletIndex];
  SetMeshOutputCounts(m.vertexCount, m.triangleCount);

  if (gtid < m.triangleCount)
  {
    uint packed     = g_meshletTriangles[m.triangleOffset + gtid];
    uint vIdx0      = (packed >> 0) & 0xFF;
    uint vIdx1      = (packed >> 8) & 0xFF;
    uint vIdx2      = (packed >> 16) & 0xFF;
    triangles[gtid] = uint3(vIdx0, vIdx1, vIdx2);
  }

  if (gtid < m.vertexCount)
  {
    uint vertexIndex = m.vertexOffset + gtid;
    vertexIndex      = g_meshletVertices[vertexIndex];

    float4x4 mvp = mul(g_instanceData[globalInstanceIndex].worldMatrix, g_framePass.viewProj);

    vertices[gtid].posH = mul(float4(g_vertices[vertexIndex].posL, 1.0), mvp);

    float3 color = float3(
        float(globalMeshletIndex & 1),
        float(globalMeshletIndex & 3) / 4,
        float(globalMeshletIndex & 7) / 8);
    vertices[gtid].color = color;
  }
}


float4 PS(MeshOutput input) : SV_TARGET
{
  return float4(input.color, 1);
}