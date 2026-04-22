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

// Output: compact list of visible instances with their resolved LOD
RWStructuredBuffer<VisibleInstance> g_visibleInstances : register(u0);

// Output: indirect dispatch args for DispatchMeshIndirect
// Layout: { uint groupCountX, uint groupCountY, uint groupCountZ }
// We also store a counter at offset 12 (byte 12) for the visible instance count
RWByteAddressBuffer g_indirectArgs : register(u1);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  // Initialize indirect args on the very first thread
  if (dtid == 0)
  {
    g_indirectArgs.Store(0, 0);  // groupCountX  — will be incremented atomically
    g_indirectArgs.Store(4, 1);  // groupCountY  = 1
    g_indirectArgs.Store(8, 1);  // groupCountZ  = 1
    g_indirectArgs.Store(12, 0); // visibleCount = 0  (our atomic counter)
  }

  GroupMemoryBarrierWithGroupSync();

  uint instanceIndex = dtid;
  if (instanceIndex >= g_instanceConstants.instanceCount)
    return;

  uint globalInstanceIdx = g_instanceConstants.instanceOffset + instanceIndex;
  float4x4 world         = g_instanceData[globalInstanceIdx].world;
  float maxScale          = getMaxScale(world);

  // ----- Frustum cull (mesh-level bounding sphere) -----
  float4 meshCenterLocal = float4(g_instanceConstants.meshBounds.xyz, 1.0f);
  float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
  float meshRadius       = g_instanceConstants.meshBounds.w * maxScale;
  float4 meshSphere      = float4(meshCenterWorld, meshRadius);

  // Broad-phase: frustum bounding sphere
  if (!visibleFrustumSphere(meshSphere, g_framePass.frustum.sphere))
    return;

  // Fine-phase: 6-plane frustum test
  if (!visibleFrustumPlanes(meshSphere, g_framePass.frustum.planes))
    return;

  // ----- LOD selection -----
  float dist = distance(g_framePass.frustum.cone.tip, meshCenterWorld);

  uint lodIdx = selectLOD(
      g_instanceConstants.lodsOffset,
      g_instanceConstants.lodsCount,
      dist,
      maxScale,
      g_framePass.proj,
      g_framePass.resolution,
      g_meshLods);

  MeshLOD activeLOD = g_meshLods[g_instanceConstants.lodsOffset + lodIdx];

  if (activeLOD.meshletCount == 0)
    return;

  // ----- Write visible instance to compact buffer -----
  uint slotIdx;
  g_indirectArgs.InterlockedAdd(12, 1, slotIdx); // atomic counter at byte 12

  VisibleInstance vi;
  vi.instanceIndex  = instanceIndex;        // local index within batch
  vi.meshletOffset  = activeLOD.meshletOffset;
  vi.meshletCount   = activeLOD.meshletCount;

  g_visibleInstances[slotIdx] = vi;

  // ----- Update indirect dispatch args -----
  // Each visible instance needs ceil(meshletCount / AS_GROUP_SIZE) AS groups
  uint groupsForThis = (activeLOD.meshletCount + AS_GROUP_SIZE - 1) / AS_GROUP_SIZE;
  g_indirectArgs.InterlockedAdd(0, groupsForThis); // add to groupCountX
}