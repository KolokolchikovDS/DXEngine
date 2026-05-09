#include "SharedRenderTypes.h"
#include <Include/Utils.hlsli>

StructuredBuffer<FrameData> g_frameData : register(t0);
StructuredBuffer<MonitorData> g_monitorData : register(t1);
StructuredBuffer<InstanceData> g_instanceData : register(t2);
StructuredBuffer<MeshletBounds> g_meshletBounds : register(t3);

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
    InstanceData instance           = g_instanceData[visibleInstance.globalInstanceIdx];
    uint globalMeshletIdx           = visibleInstance.meshletOffset + meshletRi.meshletLocalIdx;
    MeshletBounds bounds            = g_meshletBounds[globalMeshletIdx];
    FrustumData frustum             = g_frameData[0].frustum;

    float maxScale       = getMaxScale(instance.world);
    float4 centerWorld   = mul(float4(bounds.sphere.xyz, 1.0), instance.world);
    float radiusWorld    = bounds.sphere.w * maxScale;
    float4 meshletSphere = float4(centerWorld.xyz, radiusWorld);

    visible = visibleFrustumSphere(meshletSphere, frustum.sphere);
    visible = visible && visibleFrustumConeAndNearPlane(meshletSphere, frustum);
    visible = visible && visibleFrustumPlanes(meshletSphere, frustum);
    visible = visible && visibleSubPixel(centerWorld.xyz, radiusWorld, g_frameData[0].viewProj, g_monitorData[0].resolution);
    visible = visible && visibleCone(bounds, instance.world, frustum.cone.tip, g_frameData[0].viewProj, g_monitorData[0].resolution);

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