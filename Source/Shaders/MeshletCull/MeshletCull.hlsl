#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

StructuredBuffer<InstanceMatrices> g_visibleInstanceMatrices : register(t0);
StructuredBuffer<MeshletBounds> g_meshletBounds : register(t1);
StructuredBuffer<MeshletCandidate> g_meshletCandidates : register(t2);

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
    candidate                    = g_meshletCandidates[dispatchMeshletIdx];
    InstanceMatrices instance    = g_visibleInstanceMatrices[candidate.instanceIdx];
    MeshletBounds bounds         = g_meshletBounds[candidate.globalMeshletIdx];
    FrustumData frustum          = g_frameData.camera.frustum;

    float maxScale        = getMaxScale(instance.world);
    float4 centerWorld    = mul(float4(bounds.sphere.xyz, 1.0), instance.world);
    float radiusWorld     = bounds.sphere.w * maxScale;
    float4 meshletSphere  = float4(centerWorld.xyz, radiusWorld);
    float4 coneAxisCutoff = float4(bounds.coneAxis, bounds.coneCutoff);
    float pixelRadiusClip = calcPixelRadiusClip(meshletSphere, g_frameData.camera.viewProj, g_frameData.resolution);

    visible = visibleFrustumSphere(meshletSphere, frustum.sphere);
    visible = visible && visibleFrustumConeAndNearPlane(meshletSphere, frustum);
    visible = visible && visibleFrustumPlanes(meshletSphere, frustum);
    visible = visible && visibleSubPixel(pixelRadiusClip, VISIBLE_MESHLET_PIXEL_THRESHOLD);
    visible = visible && visibleCone(meshletSphere, coneAxisCutoff, instance.world, frustum.cone.tip, pixelRadiusClip);
    if ((g_frameData.cullingFlags & CULL_FLAG_GPU_MESHLET) == 0)
      visible = true;
    //TODO: add HZB.
  }

  uint waveVisibleMeshletsCount = WaveActiveCountBits(visible);
  uint waveVisibleMeshletIdx    = WavePrefixCountBits(visible);
  uint baseSlot                 = 0;
  if (WaveIsFirstLane() && waveVisibleMeshletsCount > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_MESHLETS_COUNTER_OFFSET, waveVisibleMeshletsCount, baseSlot);

  baseSlot = WaveReadLaneFirst(baseSlot);

  uint meshletOverflow = 0;
  if (waveVisibleMeshletsCount > 0)
  {
    const uint waveEnd = baseSlot + waveVisibleMeshletsCount;
    meshletOverflow    = (waveEnd > g_frameData.maxVisibleMeshlets) ? (waveEnd - g_frameData.maxVisibleMeshlets) : 0;
  }
  if (WaveIsFirstLane() && meshletOverflow > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_MESHLETS_COUNTER_OFFSET, -int(meshletOverflow));

  uint triangleCount = (isValidThread && visible) ? (candidate.packedCounts >> 8) : 0;
  uint waveTriangles = WaveActiveSum(triangleCount);
  if (WaveIsFirstLane() && waveTriangles > 0)
    g_frameCounters.InterlockedAdd(TRIANGLES_COUNTER_OFFSET, waveTriangles);

  if (visible)
  {
    uint writeIndex = baseSlot + waveVisibleMeshletIdx;

    if (writeIndex < g_frameData.maxVisibleMeshlets)
    {
      MeshletRenderItem outItem;
      outItem.instanceIdx    = candidate.instanceIdx;
      outItem.vertexOffset   = candidate.vertexOffset;
      outItem.triangleOffset = candidate.triangleOffset;
      outItem.packedCounts   = candidate.packedCounts;
      outItem.materialIndex  = candidate.materialIndex;

      g_meshletRenderItems[writeIndex] = outItem;
    }
  }
}
