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
StructuredBuffer<GpuMaterialData> g_materials : register(t3);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(u1);
RWStructuredBuffer<MeshletRenderItem> g_transparentMeshletRenderItems : register(u2);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint meshletCandidateCount = g_frameCounters.Load(MESHLET_CANDIDATE_COUNTER_OFFSET);
  uint dispatchMeshletIdx    = dtid;

  bool isValidThread = dispatchMeshletIdx < meshletCandidateCount;
  bool visible       = false;
  bool isTransparent = false;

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

    if (visible)
      isTransparent = (g_materials[candidate.materialIndex].flags & MATERIAL_FLAG_TRANSPARENT) != 0;
  }

  bool opaqueVisible = visible && !isTransparent;

  uint waveOpaqueCount       = WaveActiveCountBits(opaqueVisible);
  uint waveTransparentCount  = WaveActiveCountBits(isTransparent);
  uint waveOpaqueIdx         = WavePrefixCountBits(opaqueVisible);
  uint waveTransparentIdx    = WavePrefixCountBits(isTransparent);
  uint baseOpaqueSlot        = 0;
  uint baseTransparentSlot   = 0;
  if (WaveIsFirstLane())
  {
    if (waveOpaqueCount > 0)
      g_frameCounters.InterlockedAdd(VISIBLE_MESHLETS_COUNTER_OFFSET, waveOpaqueCount, baseOpaqueSlot);
    if (waveTransparentCount > 0)
      g_frameCounters.InterlockedAdd(VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET, waveTransparentCount, baseTransparentSlot);
  }

  baseOpaqueSlot      = WaveReadLaneFirst(baseOpaqueSlot);
  baseTransparentSlot = WaveReadLaneFirst(baseTransparentSlot);

  uint opaqueOverflow = 0;
  if (waveOpaqueCount > 0)
  {
    const uint waveEnd = baseOpaqueSlot + waveOpaqueCount;
    opaqueOverflow     = (waveEnd > g_frameData.maxVisibleMeshlets) ? (waveEnd - g_frameData.maxVisibleMeshlets) : 0;
  }
  if (WaveIsFirstLane() && opaqueOverflow > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_MESHLETS_COUNTER_OFFSET, -int(opaqueOverflow));

  uint transparentOverflow = 0;
  if (waveTransparentCount > 0)
  {
    const uint waveEnd = baseTransparentSlot + waveTransparentCount;
    transparentOverflow = (waveEnd > g_frameData.maxVisibleMeshlets) ? (waveEnd - g_frameData.maxVisibleMeshlets) : 0;
  }
  if (WaveIsFirstLane() && transparentOverflow > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET, -int(transparentOverflow));

  uint triangleCount = (isValidThread && visible) ? (candidate.packedCounts >> 8) : 0;
  uint waveTriangles = WaveActiveSum(triangleCount);
  if (WaveIsFirstLane() && waveTriangles > 0)
    g_frameCounters.InterlockedAdd(TRIANGLES_COUNTER_OFFSET, waveTriangles);

  if (visible)
  {
    MeshletRenderItem outItem;
    outItem.instanceIdx    = candidate.instanceIdx;
    outItem.vertexOffset   = candidate.vertexOffset;
    outItem.triangleOffset = candidate.triangleOffset;
    outItem.packedCounts   = candidate.packedCounts;
    outItem.materialIndex  = candidate.materialIndex;

    if (opaqueVisible)
    {
      uint writeIndex = baseOpaqueSlot + waveOpaqueIdx;
      if (writeIndex < g_frameData.maxVisibleMeshlets)
        g_meshletRenderItems[writeIndex] = outItem;
    }
    else
    {
      uint writeIndex = baseTransparentSlot + waveTransparentIdx;
      if (writeIndex < g_frameData.maxVisibleMeshlets)
        g_transparentMeshletRenderItems[writeIndex] = outItem;
    }
  }
}
