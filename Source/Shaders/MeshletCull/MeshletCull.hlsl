#include "SharedRenderTypes.h"
#include "GraphicConfig.h"
#include <Include/Utils.hlsli>

StructuredBuffer<FrameData> g_frameData : register(t0);
StructuredBuffer<MonitorData> g_monitorData : register(t1);
StructuredBuffer<InstanceData> g_instanceData : register(t2);
StructuredBuffer<MeshletBounds> g_meshletBounds : register(t3);
StructuredBuffer<MeshletCandidate> g_meshletCandidates : register(t4);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(u1);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint meshletCandidateCount = g_frameCounters.Load(MESHLET_CANDIDATE_COUNTER_OFFSET);
  uint dispatchMeshletIdx    = dtid;

  bool isValidThread = dispatchMeshletIdx < meshletCandidateCount;
  bool visible       = false;

  MeshletCandidate candidate;
  if (isValidThread)
  {
    candidate             = g_meshletCandidates[dispatchMeshletIdx];
    InstanceData instance = g_instanceData[candidate.globalInstanceIdx];
    MeshletBounds bounds  = g_meshletBounds[candidate.globalMeshletIdx];
    FrustumData frustum   = g_frameData[0].frustum;
    float4x4 viewProj     = g_frameData[0].viewProj;
    float2 resolution     = g_monitorData[0].resolution;

    float maxScale        = getMaxScale(instance.world);
    float4 centerWorld    = mul(float4(bounds.sphere.xyz, 1.0), instance.world);
    float radiusWorld     = bounds.sphere.w * maxScale;
    float4 meshletSphere  = float4(centerWorld.xyz, radiusWorld);
    float4 coneAxisCutoff = float4(bounds.coneAxis, bounds.coneCutoff);
    float pixelRadiusClip = calcPixelRadiusClip(meshletSphere, viewProj, resolution);

    visible = visibleFrustumSphere(meshletSphere, frustum.sphere);
    visible = visible && visibleFrustumConeAndNearPlane(meshletSphere, frustum);
    visible = visible && visibleFrustumPlanes(meshletSphere, frustum);
    visible = visible && visibleSubPixel(pixelRadiusClip, VISIBLE_MESHLET_PIXEL_THRESHOLD);
    visible = visible && visibleCone(meshletSphere, coneAxisCutoff, instance.world, frustum.cone.tip, pixelRadiusClip);
    //TODO: add HZB.
  }

  uint waveVisibleMeshletsCount = WaveActiveCountBits(visible);
  uint waveVisibleMeshletIdx    = WavePrefixCountBits(visible);
  uint baseSlot                 = 0;
  if (WaveIsFirstLane() && waveVisibleMeshletsCount > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_MESHLETS_COUNTER_OFFSET, waveVisibleMeshletsCount, baseSlot);

  baseSlot = WaveReadLaneFirst(baseSlot);

  if (visible)
  {
    uint writeIndex = baseSlot + waveVisibleMeshletIdx;

    if (writeIndex < MAX_VISIBLE_MESHLETS)
    {
      MeshletRenderItem outItem;
      outItem.globalInstanceIdx = candidate.globalInstanceIdx;
      outItem.vertexOffset      = candidate.vertexOffset;
      outItem.triangleOffset    = candidate.triangleOffset;
      outItem.packedCounts      = candidate.packedCounts;

      g_meshletRenderItems[writeIndex] = outItem;
    }
  }
}