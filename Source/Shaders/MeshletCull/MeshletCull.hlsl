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
ByteAddressBuffer g_meshletSuspectPrev : register(t8);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(u1);
RWStructuredBuffer<MeshletRenderItem> g_transparentMeshletRenderItems : register(u2);
RWByteAddressBuffer g_meshletVisibilityCurr : register(u3);
RWByteAddressBuffer g_meshletSuspectCurr : register(u4);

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

bool readSuspectBit(ByteAddressBuffer suspect, uint index)
{
  return (suspect.Load(visibilityWord(index) * 4) & visibilityBitMask(index)) != 0;
}

void writeSuspectBit(RWByteAddressBuffer suspect, uint index, bool value)
{
  const uint byteOffset = visibilityWord(index) * 4;
  if (value)
    suspect.InterlockedOr(byteOffset, visibilityBitMask(index));
  else
    suspect.InterlockedAnd(byteOffset, ~visibilityBitMask(index));
}

// Occlusion hysteresis: a meshlet occluded for the first time is still drawn
// (suspect); it drops out only on the second consecutive occluded verdict. Strict
// alternation (occ,vis,occ,...) therefore converges to drawn instead of flickering,
// while genuine occlusion costs a single extra depth-tested frame.
void applyHysteresis(bool hzbOccludedVerdict, bool visiblePrev, bool suspectPrev, out bool visibleNew, out bool suspectNew)
{
  if (!hzbOccludedVerdict)
  {
    visibleNew = true;
    suspectNew = false;
  }
  else if (!visiblePrev)
  {
    visibleNew = false;
    suspectNew = false;
  }
  else if (!suspectPrev)
  {
    visibleNew = true;
    suspectNew = true;
  }
  else
  {
    visibleNew = false;
    suspectNew = false;
  }
}

// Tight box transform: exact axis-aligned enclosure of an AABB under an affine map
// (row-vector convention, translation in the last row).
void transformAabb(float3 boxMin, float3 boxMax, float4x4 m, out float3 outMin, out float3 outMax)
{
  float3 center  = (boxMin + boxMax) * 0.5f;
  float3 extent  = (boxMax - boxMin) * 0.5f;
  float3 newCenter  = mul(float4(center, 1.0f), m).xyz;
  float3 newExtent  = mul(extent, abs((float3x3)m));
  outMin = newCenter - newExtent;
  outMax = newCenter + newExtent;
}

// Projects the meshlet's tight local box to a viewport-clamped UV rect plus nearest
// depth. Returns false to keep the meshlet visible (degenerate box, near-plane
// straddle, fully off-screen).
bool projectBox(float3 aabbMinLocal, float3 aabbMaxLocal, float4x4 world, float4x4 view, float P00, float P11, out float4 aabb, out float depthBox)
{
  depthBox = 0.0f;
  
  // Degenerate (unfilled) boxes keep the meshlet visible instead of testing garbage.
  if (all(aabbMinLocal == aabbMaxLocal))
    return false;

  float3 worldMin, worldMax;
  transformAabb(aabbMinLocal, aabbMaxLocal, world, worldMin, worldMax);

  float3 viewMin, viewMax;
  transformAabb(worldMin, worldMax, view, viewMin, viewMax);

  // The box straddles the near plane (or sits behind the camera): keep it visible.
  if (viewMin.z < CAMERA_Z_NEAR)
    return false;

  // Project the 8 view-space corners (all strictly in front of the camera here, so the
  // triangle projections provably land inside the corner min/max rect).
  float2 uvMin = float2(1.0f, 1.0f);
  float2 uvMax = float2(0.0f, 0.0f);
  for (uint cornerIdx = 0; cornerIdx < 8; ++cornerIdx)
  {
    float3 corner = float3(
        ((cornerIdx & 1u) != 0u) ? viewMax.x : viewMin.x,
        ((cornerIdx & 2u) != 0u) ? viewMax.y : viewMin.y,
        ((cornerIdx & 4u) != 0u) ? viewMax.z : viewMin.z);
    float2 ndc = float2(corner.x * P00 / corner.z, corner.y * P11 / corner.z);
    float2 uv  = float2(ndc.x * 0.5f + 0.5f, -ndc.y * 0.5f + 0.5f);
    uvMin = min(uvMin, uv);
    uvMax = max(uvMax, uv);
  }

  // Clamp to the viewport; a fully off-screen box stays visible (conservative:
  // the frustum sphere test passed, so the loose sphere still touches the frustum).
  aabb.xy = max(uvMin, float2(0.0f, 0.0f));
  aabb.zw = min(uvMax, float2(1.0f, 1.0f));
  if (aabb.x > aabb.z || aabb.y > aabb.w)
    return false;

  // Nearest box depth: the box encloses the triangles, so its front is at least as
  // close as the surface (conservative: culls less).
  depthBox = CAMERA_Z_NEAR / max(viewMin.z, 1e-5f);
  return true;
}

bool hzbOccluded(float3 aabbMinLocal, float3 aabbMaxLocal, float4x4 world, float4x4 view, StructuredBuffer<float> hzb)
{
  const float P00 = g_frameData.camera.proj[0][0];
  const float P11 = g_frameData.camera.proj[1][1];

  float4 aabb;
  float depthBox;
  if (!projectBox(aabbMinLocal, aabbMaxLocal, world, view, P00, P11, aabb, depthBox))
    return false;

  const uint maxLevel = (g_frameData.hzbLevelCount > 0) ? (g_frameData.hzbLevelCount - 1u) : 0u;
  const uint level  = min(uint(getOcclusionMip(aabb, g_frameData.hzbResolution.x, g_frameData.hzbResolution.y)), maxLevel);

  // Min over exactly the overlapped texels covers the rect by construction: under-
  // coverage (the false-cull direction) is impossible, and the only spill (partial
  // edge texels) can only lower the min, i.e. cull less (see sampleHzbRectMin).
  const float rectMin = sampleHzbRectMin(hzb, level, aabb.xy, aabb.zw, g_frameData.hzbResolution.x, g_frameData.hzbResolution.y);
  return depthBox <= rectMin;
}

[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint meshletCandidateCount = g_frameCounters.Load(MESHLET_CANDIDATE_COUNTER_OFFSET);
  uint dispatchMeshletIdx    = dtid;

  bool isValidThread = dispatchMeshletIdx < meshletCandidateCount;
  // Candidates hold the early phase plus the appended late phase (see ResetCounters). Each
  // phase processes only its own disjoint range so per-stage statistics count every meshlet
  // once: the late pass skips the early range (its meshlets were drawn early), the update
  // pass re-tests only the early range against the final HZB. The shadow wave processes
  // the whole range (it runs first on cleared counters, so the snapshot is empty).
  if (isValidThread && g_passIndex != CULL_PASS_EARLY && g_passIndex != CULL_PASS_SHADOW)
  {
    const uint earlyCandidateCount = g_frameCounters.Load(EARLY_MESHLET_CANDIDATE_COUNTER_OFFSET);
    if (g_passIndex == CULL_PASS_LATE)
      isValidThread = dispatchMeshletIdx >= earlyCandidateCount;
    else
      isValidThread = dispatchMeshletIdx < earlyCandidateCount;
  }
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

    if (g_passIndex == CULL_PASS_SHADOW)
    {
      // Brute-force shadow wave: accept every candidate (CPU keep + shadow LOD
      // already applied). No frustum/HZB/temporal/stats handling (see the else branch).
      visible = true;
    }
    else
    {

    float maxScale        = getMaxScale(instance.world);
    float4 centerWorld    = mul(float4(bounds.sphere.xyz, 1.0), instance.world);
    float radiusWorld     = bounds.sphere.w * maxScale;
    float4 meshletSphere  = float4(centerWorld.xyz, radiusWorld);
    float pixelRadiusClip = calcPixelRadiusClip(meshletSphere, g_frameData.camera.viewProj, g_frameData.resolution);

    const bool frustumVisible  = visibleFrustumSphere(meshletSphere, frustum.sphere)
        && visibleFrustumConeAndNearPlane(meshletSphere, frustum)
        && visibleFrustumPlanes(meshletSphere, frustum);
    const bool subpixelVisible = frustumVisible && visibleSubPixel(pixelRadiusClip, VISIBLE_MESHLET_PIXEL_THRESHOLD);
    visible                    = subpixelVisible;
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
    }

    // Alpha blended and transmissive materials share the list: both are drawn after the opaque
    // geometry, the blends for the ordering, the transmissive ones to read the frame behind them.
    isTransparent = (g_materials[candidate.materialIndex].flags & (MATERIAL_FLAG_TRANSPARENT | MATERIAL_FLAG_TRANSMISSIVE)) != 0;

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
        {
          writeVisibilityBit(g_meshletVisibilityCurr, candidate.globalMeshletIdx, true);
          writeSuspectBit(g_meshletSuspectCurr, candidate.globalMeshletIdx, false);
        }
        else
          visible = false;
      }
      else
      {
        // Transparent meshlets never write depth, so they never occlude; they are still tested
        // against the HZB built from the opaque geometry and culled when fully hidden behind it.
        if (visible && occlusionEnabled)
        {
          bool occluded;
          g_frameCounters.InterlockedAdd(HZB_TESTED_MESHLETS_COUNTER_OFFSET, 1);
          // The late pass reads the same-frame early HZB; in the culling preview the early
          // build is skipped, so it reads the previous frame's frozen-camera HZB instead.
          if ((g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0)
            occluded = hzbOccluded(bounds.aabbMin, bounds.aabbMax, instance.world, g_frameData.camera.view, g_hzbPrev);
          else
            occluded = hzbOccluded(bounds.aabbMin, bounds.aabbMax, instance.world, g_frameData.camera.view, g_hzb);

          // Hysteresis against temporal flicker (see applyHysteresis).
          bool hysteresisVisible;
          bool hysteresisSuspect;
          applyHysteresis(
              occluded,
              meshletVisPrev,
              readSuspectBit(g_meshletSuspectPrev, candidate.globalMeshletIdx),
              hysteresisVisible,
              hysteresisSuspect);
          visible = hysteresisVisible;
          writeSuspectBit(g_meshletSuspectCurr, candidate.globalMeshletIdx, hysteresisSuspect);
        }
        else
        {
          // Not HZB-tested (failed an earlier stage or testing disabled): no suspect state.
          writeSuspectBit(g_meshletSuspectCurr, candidate.globalMeshletIdx, false);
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
        bool stillSuspect = false;
        if (occlusionEnabled)
        {
          const bool occluded = hzbOccluded(bounds.aabbMin, bounds.aabbMax, instance.world, g_frameData.camera.view, g_hzb);
          // drawnEarly implies the previous visibility bit is set; hysteresis needs
          // no grace state beyond that (see applyHysteresis).
          applyHysteresis(
              occluded, true, readSuspectBit(g_meshletSuspectPrev, candidate.globalMeshletIdx), stillVisible, stillSuspect);
        }

        writeVisibilityBit(g_meshletVisibilityCurr, candidate.globalMeshletIdx, stillVisible);
        writeSuspectBit(g_meshletSuspectCurr, candidate.globalMeshletIdx, stillSuspect);

        if (!stillVisible && occlusionEnabled)
          g_frameCounters.InterlockedAdd(OCCLUDED_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
    }

    isTransparent = (g_materials[candidate.materialIndex].flags & (MATERIAL_FLAG_TRANSPARENT | MATERIAL_FLAG_TRANSMISSIVE)) != 0;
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

  // Frame-wide statistics skip the shadow wave (its set differs from the drawn one).
  const bool countStats = !isPreviewEarlyPass && g_passIndex != CULL_PASS_SHADOW;

  uint triangleCount = (isValidThread && visible && countStats) ? (candidate.packedCounts >> 8) : 0;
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
        if (countStats)
          g_frameCounters.InterlockedAdd(TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
    else
    {
      uint writeIndex = baseTransparentSlot + waveTransparentIdx;
      if (writeIndex < g_frameData.maxVisibleMeshlets)
      {
        g_transparentMeshletRenderItems[writeIndex] = outItem;
        if (countStats)
          g_frameCounters.InterlockedAdd(TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET, 1);
      }
    }
  }
}