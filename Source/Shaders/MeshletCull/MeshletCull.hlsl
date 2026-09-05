#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_passIndex;
}

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

StructuredBuffer<InstanceMatrices> g_visibleInstanceMatrices : register(t0);
StructuredBuffer<MeshletBounds> g_meshletBounds : register(t1);
StructuredBuffer<MeshletCandidate> g_meshletCandidates : register(t2);
StructuredBuffer<GpuMaterialData> g_materials : register(t3);
ByteAddressBuffer g_meshletVisibilityPrev : register(t4);
ByteAddressBuffer g_instanceVisibilityPrev : register(t5);
StructuredBuffer<float> g_hzb : register(t6);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(u1);
RWStructuredBuffer<MeshletRenderItem> g_transparentMeshletRenderItems : register(u2);
RWByteAddressBuffer g_meshletVisibilityCurr : register(u3);

uint visibilityWord(uint index) { return index >> 5; }
uint visibilityBitMask(uint index) { return 1u << (index & 31); }

bool readVisibilityBit(ByteAddressBuffer visibility, uint index)
{
  return (visibility.Load(visibilityWord(index) * 4) & visibilityBitMask(index)) != 0;
}

void writeVisibilityBit(RWByteAddressBuffer visibility, uint index, bool value)
{
  const uint byteOffset = visibilityWord(index) * 4;
  if (value)
    visibility.InterlockedOr(byteOffset, visibilityBitMask(index));
  else
    visibility.InterlockedAnd(byteOffset, ~visibilityBitMask(index));
}

bool hzbOccluded(float3 centerWorld, float radiusWorld, float4x4 view)
{
  const float P00 = g_frameData.camera.proj[0][0];
  const float P11 = g_frameData.camera.proj[1][1];

  float4 centerView = mul(float4(centerWorld, 1.0f), view);

  float4 aabb;
  if (!projectSphere(centerView.xyz, radiusWorld, CAMERA_Z_NEAR, P00, P11, aabb))
    return false; // sphere intersects the near plane, keep it visible

  const uint maxLevel = (g_frameData.hzbLevelCount > 0) ? (g_frameData.hzbLevelCount - 1u) : 0u;
  const uint level  = min(uint(getOcclusionMip(aabb, g_frameData.hzbResolution.x, g_frameData.hzbResolution.y)), maxLevel);
  const float depth = sampleHzbMin(g_hzb, level, (aabb.xy + aabb.zw) * 0.5f, g_frameData.hzbResolution.x, g_frameData.hzbResolution.y);
  const float depthSphere = CAMERA_Z_NEAR / max(centerView.z - radiusWorld, 1e-5f);

  return !(depthSphere > depth);
}

[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint meshletCandidateCount = g_frameCounters.Load(MESHLET_CANDIDATE_COUNTER_OFFSET);
  uint dispatchMeshletIdx    = dtid;

  bool isValidThread = dispatchMeshletIdx < meshletCandidateCount;
  bool visible       = false;
  bool isTransparent = false;
  bool occlusionEnabled = (g_frameData.cullingFlags & CULL_FLAG_GPU_OCCLUSION_HZB) != 0;

  MeshletCandidate candidate;
  [flatten] if (isValidThread)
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

    isTransparent = (g_materials[candidate.materialIndex].flags & MATERIAL_FLAG_TRANSPARENT) != 0;

    const bool instanceVisPrev = readVisibilityBit(g_instanceVisibilityPrev, candidate.sourceInstanceIdx);
    const bool meshletVisPrev  = readVisibilityBit(g_meshletVisibilityPrev, candidate.globalMeshletIdx);

    if (g_passIndex == CULL_PASS_EARLY)
    {
      // Only render meshlets that were visible last frame; their fragments rebuild the HZB.
      visible = visible && meshletVisPrev;
    }
    else
    {
      // Skip meshlets already rendered in the early pass, but still evaluate occlusion so
      // persistent visibility reflects the current frame (matching the reference behavior).
      const bool drawnEarly = instanceVisPrev && meshletVisPrev;

      if (visible && occlusionEnabled && !isTransparent)
        visible = !hzbOccluded(centerWorld.xyz, radiusWorld, g_frameData.camera.view);

      writeVisibilityBit(g_meshletVisibilityCurr, candidate.globalMeshletIdx, visible);

      if (!visible && occlusionEnabled && !isTransparent)
        g_frameCounters.InterlockedAdd(OCCLUDED_MESHLETS_COUNTER_OFFSET, 1);

      // In the culling preview the early pass only feeds the camera-1 depth buffer, so the late
      // pass must draw every surviving meshlet; the drawn-early skip would lose them from color.
      const bool preview = (g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0;
      if (drawnEarly && !preview)
        visible = false;
    }
  }

  bool transparentVisible = visible && isTransparent;
  bool opaqueVisible      = visible && !isTransparent;

  uint waveOpaqueCount       = WaveActiveCountBits(opaqueVisible);
  uint waveTransparentCount  = WaveActiveCountBits(transparentVisible);
  uint waveOpaqueIdx         = WavePrefixCountBits(opaqueVisible);
  uint waveTransparentIdx    = WavePrefixCountBits(transparentVisible);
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
      {
        g_meshletRenderItems[writeIndex] = outItem;
        g_frameCounters.InterlockedAdd(TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
    else
    {
      uint writeIndex = baseTransparentSlot + waveTransparentIdx;
      if (writeIndex < g_frameData.maxVisibleMeshlets)
      {
        g_transparentMeshletRenderItems[writeIndex] = outItem;
        g_frameCounters.InterlockedAdd(TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
  }
}