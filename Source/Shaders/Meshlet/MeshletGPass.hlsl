#include <Include/Common/Common.hlsli>

cbuffer CBFrame : register(b0)
{
    FrameData g_framePass;
};

cbuffer PushConstants : register(b1)
{
    SMeshletPushConstants g_instance;
};

StructuredBuffer<InstanceData> g_instanceData : register(t0);
StructuredBuffer<uint> g_instanceInds : register(t1);

StructuredBuffer<Vertex> g_vertices : register(t2);
StructuredBuffer<Meshlet> g_meshlets : register(t3);
StructuredBuffer<uint> g_meshletVerts : register(t4);
StructuredBuffer<uint> g_meshletTris : register(t5);


struct MeshOutput
{
    float4 position : SV_POSITION;
    float3 color : COLOR;
};


[NumThreads(128, 1, 1)]
[OutputTopology("triangle")]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    out indices uint3 triangles[128],
    out vertices MeshOutput vertices[64])
{
    Meshlet m = g_meshlets[gid];
    SetMeshOutputCounts(m.vertexCount, m.triangleCount);
       
    if (gtid < m.triangleCount)
    {
        uint packed = g_meshletTris[m.triangleOffset + gtid];
        uint vIdx0 = (packed >> 0) & 0xFF;
        uint vIdx1 = (packed >> 8) & 0xFF;
        uint vIdx2 = (packed >> 16) & 0xFF;
        triangles[gtid] = uint3(vIdx0, vIdx1, vIdx2);
    }

    if (gtid < m.vertexCount)
    {
        uint vertexIndex = m.vertexOffset + gtid;
        vertexIndex = g_meshletVerts[vertexIndex];

      float4x4 mvp = mul(g_instanceData)
        vertices[gtid].Position = mul(float4(vertices[vertexIndex].Position, 1.0), mvp);
        
        float3 color = float3(
            float(gid & 1),
            float(gid & 3) / 4,
            float(gid & 7) / 8);
        vertices[gtid].Color = color;
    }
}


float4 PS(MeshOutput input) : SV_TARGET
{
    return float4(input.color, 1);
}