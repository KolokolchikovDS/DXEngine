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
RWStructuredBuffer<DispatchIndirectArgs> g_indirectArgs : register(u1);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint globalInstanceIdx = dtid;
  if (globalInstanceIdx >= g_instanceCount)
    return;

  InstanceData instanceData            = g_instanceData[globalInstanceIdx];
  float4x4 world                       = instanceData.world;
  uint batchIndex                      = instanceData.batchIndex;
  InstancedBatchPayload instancedBatch = g_instancedBatchPayload[batchIndex];
  float maxScale                       = getMaxScale(world);

  float4 meshCenterLocal = float4(instancedBatch.meshBounds.xyz, 1.0f);
  float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
  float meshRadius       = instancedBatch.meshBounds.w * maxScale;
  float4 meshSphere      = float4(meshCenterWorld, meshRadius);

  bool visible = visibleFrustumSphere(meshSphere, g_frameData[0].frustum.sphere);
  visible      = visible && visibleFrustumPlanes(meshSphere, g_frameData[0].frustum);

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
    MeshLod activeLOD = g_meshLods[instancedBatch.lodsOffset + lodIdx];
    
    uint localIdx  = WavePrefixCountBits(true);
    uint waveCount = WaveActiveCountBits(true);
    uint baseSlot;
    if (WaveIsFirstLane())
      InterlockedAdd(g_indirectArgs[0].visibleInstanceCount, waveCount, baseSlot);
    baseSlot = WaveReadLaneFirst(baseSlot);

    VisibleInstance vi;
    vi.globalInstanceIdx = globalInstanceIdx;
    vi.meshletOffset     = activeLOD.meshletOffset;
    vi.meshletCount      = activeLOD.meshletCount;
    g_visibleInstances[baseSlot + localIdx] = vi;

    InterlockedAdd(g_indirectArgs[0].meshletCount, vi.meshletCount);
  }
}