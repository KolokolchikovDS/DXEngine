#include <Include/Common.hlsli>
#include <Include/Utils.hlsli>

cbuffer CBFrame : register(b0)
{
  FrameData g_framePass;
};

cbuffer PushConstants : register(b1)
{
  InstancedMeshletPushConstants g_instanceConstants;
};

StructuredBuffer<InstanceData> g_instanceData : register(t0);
StructuredBuffer<MeshLOD> g_meshLods : register(t1);
StructuredBuffer<VertexPosition> g_vertexPositions : register(t2);
StructuredBuffer<VertexAttributes> g_vertexAttributes : register(t3);
StructuredBuffer<Meshlet> g_meshlets : register(t4);
StructuredBuffer<float4> g_meshletBounds : register(t5);
StructuredBuffer<uint> g_meshletVertices : register(t6);
StructuredBuffer<uint> g_meshletTriangles : register(t7);
StructuredBuffer<uint> g_meshletCones : register(t8);
StructuredBuffer<VisibleInstance> g_visibleInstances : register(t9);
ByteAddressBuffer g_indirectArgs : register(t10);

struct MeshOutput
{
  float4 posH : SV_POSITION;
  float3 color : COLOR;
};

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
    uint gid : SV_GroupID)
{
  bool visible = false;
  uint foundInstance = 0;
  uint meshletGlobalIdx = 0;
  bool found = false;

  // Each AS group covers AS_GROUP_SIZE meshlets.
  // Indirect dispatch launched sum of ceil(meshletCount_i / AS_GROUP_SIZE) groups
  // across all visible instances. We scan to find which instance this group belongs to.
  uint visibleInstancesCount = g_indirectArgs.Load(12); // actual count written by cull pass
  uint accumulatedGroups = 0;

  for (uint i = 0; i < visibleInstancesCount; ++i)
  {
    VisibleInstance vi = g_visibleInstances[i]; // end of valid entries

    uint groupsForThis = (vi.meshletCount + AS_GROUP_SIZE - 1) / AS_GROUP_SIZE;

    if (gid < accumulatedGroups + groupsForThis)
    {
      uint localGroup = gid - accumulatedGroups;
      uint candidateMeshletIndex = localGroup * AS_GROUP_SIZE + gtid;

      foundInstance = vi.instanceIndex;

      if (candidateMeshletIndex < vi.meshletCount)
      {
        uint globalMeshletIdx = vi.meshletOffset + candidateMeshletIndex;
        uint globalInstanceIdx = g_instanceConstants.instanceOffset + vi.instanceIndex;
        float4x4 world = g_instanceData[globalInstanceIdx].world;
        float maxScale = getMaxScale(world);

        float4 bounds = g_meshletBounds[globalMeshletIdx];
        float4 centerWorld = mul(float4(bounds.xyz, 1.0), world);
        float radiusWorld = bounds.w * maxScale;
        float4 meshletSphere = float4(centerWorld.xyz, radiusWorld);

        visible = visibleSubPixel(centerWorld.xyz, radiusWorld, g_framePass.viewProj, g_framePass.resolution);
        visible = visible && visibleFrustumSphere(meshletSphere, g_framePass.frustum.sphere);
        visible = visible && visibleFrustumConeAndNearPlane(meshletSphere, g_framePass.frustum.cone, g_framePass.frustum.planes);
        visible = visible && visibleFrustumPlanes(meshletSphere, g_framePass.frustum.planes);

        meshletGlobalIdx = globalMeshletIdx;
      }

      found = true;
      break;
    }

    accumulatedGroups += groupsForThis;
  }

  if (visible)
  {
    uint slotIdx = WavePrefixCountBits(visible);
    s_payload.instanceIndices[slotIdx] = foundInstance;
    s_payload.meshletIndices[slotIdx] = meshletGlobalIdx;
  }

  uint visibleCount = WaveActiveCountBits(visible);
  DispatchMesh(visibleCount, 1, 1, s_payload);
}

[outputtopology("triangle")]
[numthreads(128, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload Payload payload,
    out indices uint3 triangles[128],
    out vertices MeshOutput vertices[64])
{
  uint localInstanceIndex = payload.instanceIndices[gid];
  uint globalMeshletIndex = payload.meshletIndices[gid];
  uint globalInstanceIndex = g_instanceConstants.instanceOffset + localInstanceIndex;

  Meshlet m = g_meshlets[globalMeshletIndex];
  SetMeshOutputCounts(m.vertexCount, m.triangleCount);

  if (gtid < m.triangleCount)
  {
    uint packed = g_meshletTriangles[m.triangleOffset + gtid];
    uint vIdx0 = (packed >> 0) & 0xFF;
    uint vIdx1 = (packed >> 8) & 0xFF;
    uint vIdx2 = (packed >> 16) & 0xFF;
    triangles[gtid] = uint3(vIdx0, vIdx1, vIdx2);
  }

  if (gtid < m.vertexCount)
  {
    uint vertexIndex = m.vertexOffset + gtid;
    vertexIndex = g_meshletVertices[vertexIndex];

    vertices[gtid].posH = mul(
        float4(g_vertexPositions[vertexIndex].x, g_vertexPositions[vertexIndex].y, g_vertexPositions[vertexIndex].z, 1.0),
        g_instanceData[globalInstanceIndex].mvp);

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