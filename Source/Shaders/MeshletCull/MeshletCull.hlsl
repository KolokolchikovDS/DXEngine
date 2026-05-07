#include "SharedRenderTypes.h"
#include <Include/Utils.hlsli>

StructuredBuffer<FrameData> g_frameData : register(t0);
StructuredBuffer<MonitorData> g_monitorData : register(t1);
StructuredBuffer<InstanceData> g_instanceData : register(t2);
StructuredBuffer<float4> g_meshletBounds : register(t3);
StructuredBuffer<uint> g_meshletCones : register(t4);
StructuredBuffer<VisibleInstance> g_visibleInstances : register(t5);
StructuredBuffer<MeshletRenderItem> g_meshletCandidates : register(t6);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(u1);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint meshletCandidateCount = g_frameCounters.Load(MESHLET_CANDIDATE_COUNTER_OFFSET);
  uint dispatchMeshletIdx    = dtid;

  bool isValidThread = dispatchMeshletIdx < meshletCandidateCount;
  bool visible       = false;

  MeshletRenderItem meshletRi;

  if (isValidThread)
  {
    meshletRi                       = g_meshletCandidates[dispatchMeshletIdx];
    VisibleInstance visibleInstance = g_visibleInstances[meshletRi.instanceIdx];
    InstanceData instanceData       = g_instanceData[visibleInstance.globalInstanceIdx];
    uint globalMeshletIdx           = visibleInstance.meshletOffset + meshletRi.meshletLocalIdx;
    float4 meshletBounds            = g_meshletBounds[globalMeshletIdx];

    float maxScale       = getMaxScale(instanceData.world);
    float4 centerWorld   = mul(float4(meshletBounds.xyz, 1.0), instanceData.world);
    float radiusWorld    = meshletBounds.w * maxScale;
    float4 meshletSphere = float4(centerWorld.xyz, radiusWorld);

    visible = visibleFrustumSphere(meshletSphere, g_frameData[0].frustum.sphere);
    visible = visible && visibleFrustumConeAndNearPlane(meshletSphere, g_frameData[0].frustum);
    visible = visible && visibleFrustumPlanes(meshletSphere, g_frameData[0].frustum);
    visible = visible && visibleSubPixel(centerWorld.xyz, radiusWorld, g_frameData[0].viewProj, g_monitorData[0].resolution);
    //visible = visible && visibleCone(g_meshletCones[globalMeshletIdx], centerWorld.xyz, radiusWorld, instanceData.world, g_frameData[0].frustum.cone.tip);
   // visible = visible && visibleCone2(g_meshletCones[globalMeshletIdx], centerWorld.xyz, meshletBounds.w, instanceData.world, g_frameData[0].frustum.cone.tip);
    
    //TODO: add HZB.
  }

  uint waveVisibleMeshletsCount = WaveActiveCountBits(visible);
  uint waveVisibleMeshletIdx    = WavePrefixCountBits(visible);
  uint baseSlot                 = 0;
  if (WaveIsFirstLane() && waveVisibleMeshletsCount > 0)
  {
    g_frameCounters.InterlockedAdd(VISIBLE_MESHLETS_COUNTER_OFFSET, waveVisibleMeshletsCount, baseSlot);
  }
  baseSlot = WaveReadLaneFirst(baseSlot);

  if (visible)
  {
    uint writeIndex = baseSlot + waveVisibleMeshletIdx;
    if (writeIndex < MAX_VISIBLE_MESHLETS)
      g_meshletRenderItems[writeIndex] = meshletRi;
  }
}