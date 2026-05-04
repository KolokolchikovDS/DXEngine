#include "SharedRenderTypes.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_instanceCount;
};

StructuredBuffer<FrameData> g_frameData : register(t0);
StructuredBuffer<MonitorData> g_monitorData : register(t1);
StructuredBuffer<InstancedBatchPayload> g_instancedBatchPayload : register(t2);
StructuredBuffer<InstanceData> g_instanceData : register(t3);
StructuredBuffer<MeshLod> g_meshLods : register(t4);

RWStructuredBuffer<VisibleInstance> g_visibleInstances : register(u0);
RWByteAddressBuffer g_frameCounters : register(u1);
RWStructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(u2);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint globalInstanceIdx = dtid;

  bool isValidThread     = globalInstanceIdx < g_instanceCount;
  bool visible           = false;
  uint localMeshletCount = 0;

  uint batchIndex   = 0;
  MeshLod activeLOD = (MeshLod)0;

  if (isValidThread)
  {
    InstanceData instanceData            = g_instanceData[globalInstanceIdx];
    float4x4 world                       = instanceData.world;
    batchIndex                           = instanceData.batchIndex;
    InstancedBatchPayload instancedBatch = g_instancedBatchPayload[batchIndex];
    float maxScale                       = getMaxScale(world);

    float4 meshCenterLocal = float4(instancedBatch.meshBounds.xyz, 1.0f);
    float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
    float meshRadius       = instancedBatch.meshBounds.w * maxScale;
    float4 meshSphere      = float4(meshCenterWorld, meshRadius);

    visible = visibleFrustumSphere(meshSphere, g_frameData[0].frustum.sphere);
    visible = visible && visibleFrustumPlanes(meshSphere, g_frameData[0].frustum);

    if (visible)
    {
      float dist  = distance(g_frameData[0].frustum.cone.tip, meshCenterWorld);
      uint lodIdx = selectLOD(
          instancedBatch.lodsOffset,
          instancedBatch.lodsCount,
          dist,
          maxScale,
          g_frameData[0].proj,
          g_monitorData[0].resolution,
          g_meshLods);

      activeLOD         = g_meshLods[instancedBatch.lodsOffset + lodIdx];
      localMeshletCount = activeLOD.meshletCount;
    }
  }

  // Instance Compaction
  uint waveInstanceCount = WaveActiveCountBits(visible);
  uint localInstanceIdx  = WavePrefixCountBits(visible);

  uint baseInstanceSlot = 0;
  if (WaveIsFirstLane() && waveInstanceCount > 0)
  {
    g_frameCounters.InterlockedAdd(VISIBLE_INSTANCES_COUNTER_OFFSET, waveInstanceCount, baseInstanceSlot);
  }
  baseInstanceSlot = WaveReadLaneFirst(baseInstanceSlot);

  // Meshlet Compaction 
  uint waveTotalMeshlets  = WaveActiveSum(localMeshletCount);
  uint wavePrefixMeshlets = WavePrefixSum(localMeshletCount);

  uint baseMeshletSlot = 0;
  if (WaveIsFirstLane() && waveTotalMeshlets > 0)
  {
    g_frameCounters.InterlockedAdd(MESHLET_CANDIDATE_COUNTER_OFFSET, waveTotalMeshlets, baseMeshletSlot);
  }
  baseMeshletSlot = WaveReadLaneFirst(baseMeshletSlot);

  //  Memory Writes
  if (visible)
  {
    VisibleInstance vi;
    vi.globalInstanceIdx = globalInstanceIdx;
    vi.meshBatchIdx      = batchIndex;
    vi.meshletOffset     = activeLOD.meshletOffset;
    vi.meshletCount      = activeLOD.meshletCount;

    uint visibleInstancesIndex = baseInstanceSlot + localInstanceIdx;
    if (visibleInstancesIndex < MAX_VISIBLE_INSTANCES)
      g_visibleInstances[visibleInstancesIndex] = vi;

    // Expand meshlets: write instance index for each meshlet
    uint startSlot = baseMeshletSlot + wavePrefixMeshlets;
    for (uint i = 0; i < localMeshletCount; ++i)
    {
      uint writeIndex = startSlot + i;

      if (writeIndex < MAX_VISIBLE_MESHLETS)
      {
        MeshletRenderItem mri;
        mri.instanceIdx                  = visibleInstancesIndex;
        mri.meshletLocalIdx              = i;
        g_meshletRenderItems[writeIndex] = mri;
      }
    }
  }
}