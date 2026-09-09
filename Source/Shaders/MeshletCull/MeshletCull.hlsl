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
StructuredBuffer<float> g_hzbPrev : register(t7);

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

bool hzbOccluded(float3 centerWorld, float radiusWorld, float4x4 view, StructuredBuffer<float> hzb)
{
  const float P00 = g_frameData.camera.proj[0][0];
  const float P11 = g_frameData.camera.proj[1][1];

  float4 centerView = mul(float4(centerWorld, 1.0f), view);

  float4 aabb;
  if (!projectSphere(centerView.xyz, radiusWorld, CAMERA_Z_NEAR, P00, P11, aabb))
    return false; // sphere intersects the near plane, keep it visible

  const uint maxLevel = (g_frameData.hzbLevelCount > 0) ? (g_frameData.hzbLevelCount - 1u) : 0u;
  const uint level  = min(uint(getOcclusionMip(aabb, g_frameData.hzbResolution.x, g_frameData.hzbResolution.y)), maxLevel);
  const float depthSphere = CAMERA_Z_NEAR / max(centerView.z - radiusWorld, 1e-5f);

  // A single center tap over-occludes spheres seen through openings: the rect can cover a
  // near occluder while the sphere itself is visible past its edges. Cull only when every
  // tap agrees the sphere is behind the stored depth.
  const float2 taps[5] = {
    (aabb.xy + aabb.zw) * 0.5f,
    aabb.xy,
    float2(aabb.z, aabb.y),
    float2(aabb.x, aabb.w),
    aabb.zw,
  };
  for (uint tapIdx = 0; tapIdx < 5; ++tapIdx)
  {
    const float depth = sampleHzbMin(hzb, level, taps[tapIdx], g_frameData.hzbResolution.x, g_frameData.hzbResolution.y);
    if (depthSphere > depth)
      return false;
  }
  return true;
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

  // In the culling preview the early pass renders depth only; its render items are re-emitted
  // by the late color pass, so they must not count toward the frame-wide drawn statistics.
  const bool isPreviewEarlyPass = g_passIndex == CULL_PASS_EARLY && (g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0;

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

    const bool frustumVisible  = visibleFrustumSphere(meshletSphere, frustum.sphere)
        && visibleFrustumConeAndNearPlane(meshletSphere, frustum)
        && visibleFrustumPlanes(meshletSphere, frustum);
    const bool subpixelVisible = frustumVisible && visibleSubPixel(pixelRadiusClip, VISIBLE_MESHLET_PIXEL_THRESHOLD);
    const bool coneVisible     = subpixelVisible && visibleCone(meshletSphere, coneAxisCutoff, instance.world, frustum.cone.tip, pixelRadiusClip);
    visible                    = coneVisible;
    if ((g_frameData.cullingFlags & CULL_FLAG_GPU_MESHLET) == 0)
    {
      visible = true;
    }
    else if (g_passIndex == CULL_PASS_LATE)
    {
      // Count the first rejecting stage per meshlet so the overlay shows what each test culls.
      // HZB rejections are already counted through OCCLUDED_MESHLETS_COUNTER_OFFSET below.
      if (!frustumVisible)
        g_frameCounters.InterlockedAdd(CULLED_FRUSTUM_MESHLETS_COUNTER_OFFSET, 1);
      else if (!subpixelVisible)
        g_frameCounters.InterlockedAdd(CULLED_SUBPIXEL_MESHLETS_COUNTER_OFFSET, 1);
      else if (!coneVisible)
        g_frameCounters.InterlockedAdd(CULLED_CONE_MESHLETS_COUNTER_OFFSET, 1);
    }

    isTransparent = (g_materials[candidate.materialIndex].flags & MATERIAL_FLAG_TRANSPARENT) != 0;

    const bool instanceVisPrev = readVisibilityBit(g_instanceVisibilityPrev, candidate.sourceInstanceIdx);
    const bool meshletVisPrev  = readVisibilityBit(g_meshletVisibilityPrev, candidate.globalMeshletIdx);

    if (g_passIndex == CULL_PASS_EARLY)
    {
      // Only render meshlets that were visible last frame; their fragments rebuild the HZB.
      visible = visible && meshletVisPrev;
    }
    else if (g_passIndex == CULL_PASS_LATE)
    {
      const bool drawnEarly = instanceVisPrev && meshletVisPrev;

      if (drawnEarly)
      {
        // Already rendered by the early pass. In the culling preview the early pass is depth-only,
        // so the late pass is the single color pass and must draw the drawn-early meshlets too.
        // The bit is persisted here so the color pass draws them; the update phase re-evaluates
        // it against the updated HZB in both modes.
        if ((g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0)
          writeVisibilityBit(g_meshletVisibilityCurr, candidate.globalMeshletIdx, true);
        else
          visible = false;
      }
      else
      {
        // Transparent meshlets never write depth, so they never occlude; they are still tested
        // against the HZB built from the opaque geometry and culled when fully hidden behind it.
        if (visible && occlusionEnabled)
        {
          // The late pass reads the same-frame early HZB; in the culling preview the early
          // build is skipped, so it reads the previous frame's frozen-camera HZB instead.
          if ((g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0)
            visible = !hzbOccluded(centerWorld.xyz, radiusWorld, g_frameData.camera.view, g_hzbPrev);
          else
            visible = !hzbOccluded(centerWorld.xyz, radiusWorld, g_frameData.camera.view, g_hzb);
        }

        writeVisibilityBit(g_meshletVisibilityCurr, candidate.globalMeshletIdx, visible);

        if (!visible && occlusionEnabled)
          g_frameCounters.InterlockedAdd(OCCLUDED_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
    else
    {
      // Update phase: re-test the meshlets drawn in the early pass against the HZB built from the
      // final frame depth (early + late) and drop the ones occluded by the late pass geometry.
      const bool drawnEarly = instanceVisPrev && meshletVisPrev;
      visible = false;

      if (drawnEarly)
      {
        bool stillVisible = true;
        if (occlusionEnabled)
          stillVisible = !hzbOccluded(centerWorld.xyz, radiusWorld, g_frameData.camera.view, g_hzb);

        writeVisibilityBit(g_meshletVisibilityCurr, candidate.globalMeshletIdx, stillVisible);

        if (!stillVisible && occlusionEnabled)
          g_frameCounters.InterlockedAdd(OCCLUDED_MESHLETS_COUNTER_OFFSET, 1);
      }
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

  uint triangleCount = (isValidThread && visible && !isPreviewEarlyPass) ? (candidate.packedCounts >> 8) : 0;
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
        if (!isPreviewEarlyPass)
          g_frameCounters.InterlockedAdd(TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
    else
    {
      uint writeIndex = baseTransparentSlot + waveTransparentIdx;
      if (writeIndex < g_frameData.maxVisibleMeshlets)
      {
        g_transparentMeshletRenderItems[writeIndex] = outItem;
        if (!isPreviewEarlyPass)
          g_frameCounters.InterlockedAdd(TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
  }
}