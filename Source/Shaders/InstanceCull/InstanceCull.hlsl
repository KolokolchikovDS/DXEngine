#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_instanceCount;
  uint g_passIndex;
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

StructuredBuffer<InstancedBatch> g_instancedBatchPayload : register(t0);
StructuredBuffer<InstanceTransform> g_instanceTransforms : register(t1);
StructuredBuffer<MeshLod> g_meshLods : register(t2);
StructuredBuffer<Meshlet> g_meshlets : register(t3);
ByteAddressBuffer g_instanceVisibilityPrev : register(t4);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletCandidate> g_meshletCandidates : register(u1);
RWStructuredBuffer<InstanceMatrices> g_visibleInstanceMatrices : register(u2);
RWByteAddressBuffer g_instanceVisibilityCurr : register(u3);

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

[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint globalInstanceIdx = dtid;

  bool isValidThread     = globalInstanceIdx < g_instanceCount;
  bool visible           = false;
  uint localMeshletCount = 0;
  uint instanceMaterial  = 0;

  MeshLod activeLOD = (MeshLod)0;
  float4x4 world    = (float4x4)0;
  float4x4 mvp      = (float4x4)0;

  [flatten] if (isValidThread)
  {
    InstanceTransform instanceTransform    = g_instanceTransforms[globalInstanceIdx];
    FrustumData frustum                    = g_frameData.camera.frustum;
    uint2 resolution                       = g_frameData.resolution;
    CameraData camera                      = g_frameData.camera;
    float3 position                        = instanceTransform.position;
    float4 rotation                        = decodeRotation(instanceTransform.rotX, instanceTransform.rotY, instanceTransform.rotZ);
    float3 scale                           = decodeScale(instanceTransform.scaleX, instanceTransform.scaleY, instanceTransform.scaleZ);
    uint batchIndex                        = instanceTransform.batchIndex;
    InstancedBatch instancedBatch          = g_instancedBatchPayload[batchIndex];
    instanceMaterial                       = instancedBatch.materialIndex;
    float maxScale                         = max(abs(scale.x), max(abs(scale.y), abs(scale.z)));

    world = buildWorldMatrix(position, rotation, scale);
    mvp   = mul(world, g_frameData.renderCamera.viewProj);

    float4 meshCenterLocal = float4(instancedBatch.meshBounds.xyz, 1.0f);
    float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
    float meshRadius       = instancedBatch.meshBounds.w * maxScale;
    float4 meshSphere      = float4(meshCenterWorld, meshRadius);
    float pixelRadiusClip  = calcPixelRadiusClip(meshSphere, camera.viewProj, resolution);

    if (g_passIndex == CULL_PASS_SHADOW)
    {
      // Brute-force shadow wave: every CPU-kept instance emits its bounded-error
      // shadow LOD. No frustum/HZB/subpixel/temporal/stats tests (see the else branch).
      visible = true;
      if (instancedBatch.shadowLodCount > 0)
      {
        activeLOD         = g_meshLods[instancedBatch.shadowLodOffset];
        localMeshletCount = activeLOD.meshletCount;
      }
    }
    else
    {
    visible = visibleFrustumSphere(meshSphere, frustum.sphere);
    visible = visible && visibleFrustumPlanes(meshSphere, frustum);
    visible = visible && visibleSubPixel(pixelRadiusClip, VISIBLE_INSTANCE_PIXEL_THRESHOLD);

    if ((g_frameData.cullingFlags & CULL_FLAG_GPU_INSTANCE) == 0)
      visible = true;

    // The early pass only processes instances that were visible last frame; their previously
    // visible meshlets are rendered to rebuild the HZB. Newly appearing instances are handled
    // by the late pass against the freshly built HZB.
    if (g_passIndex == CULL_PASS_EARLY && !readVisibilityBit(g_instanceVisibilityPrev, globalInstanceIdx))
      visible = false;

    // Persist this frame's instance visibility for the next frame's early pass.
    if (g_passIndex == CULL_PASS_LATE)
      writeVisibilityBit(g_instanceVisibilityCurr, globalInstanceIdx, visible);

    // Select the LOD for every instance so the late pass can accumulate frame-wide scene totals
    // even for instances rejected by earlier culling stages.
    if (instancedBatch.lodsCount > 0)
    {
      float dist = distance(frustum.cone.tip, meshCenterWorld);
      uint lodIdx = selectLOD(
          instancedBatch.lodsOffset,
          instancedBatch.lodsCount,
          dist,
          maxScale,
          camera.proj,
          resolution,
          g_meshLods);

      activeLOD         = g_meshLods[instancedBatch.lodsOffset + lodIdx];
      localMeshletCount = visible ? activeLOD.meshletCount : 0;
    }

    // Frame-wide totals over every instance's selected LOD, independent of culling results.
    if (g_passIndex == CULL_PASS_LATE && (g_frameData.cullingFlags & CULL_FLAG_GPU_STATS) != 0 && activeLOD.meshletCount > 0)
    {
      uint lodTriangleCount = 0;
      for (uint meshletIdx = 0; meshletIdx < activeLOD.meshletCount; ++meshletIdx)
        lodTriangleCount += g_meshlets[activeLOD.meshletOffset + meshletIdx].triangleCount;

      g_frameCounters.InterlockedAdd(ALL_MESHLETS_COUNTER_OFFSET, activeLOD.meshletCount);
      g_frameCounters.InterlockedAdd(ALL_TRIANGLES_COUNTER_OFFSET, lodTriangleCount);
    }
    }
  }

  uint waveTotalMeshlets  = WaveActiveSum(localMeshletCount);
  uint wavePrefixMeshlets = WavePrefixSum(localMeshletCount);
  uint baseMeshletSlot    = 0;
  if (WaveIsFirstLane() && waveTotalMeshlets > 0)
  {
    g_frameCounters.InterlockedAdd(MESHLET_CANDIDATE_COUNTER_OFFSET, waveTotalMeshlets, baseMeshletSlot);
  }
  baseMeshletSlot = WaveReadLaneFirst(baseMeshletSlot);

  uint candidateOverflow = 0;
  if (waveTotalMeshlets > 0)
  {
    const uint waveEnd = baseMeshletSlot + waveTotalMeshlets;
    candidateOverflow  = (waveEnd > g_frameData.maxVisibleMeshlets) ? (waveEnd - g_frameData.maxVisibleMeshlets) : 0;
  }
  if (WaveIsFirstLane() && candidateOverflow > 0)
    g_frameCounters.InterlockedAdd(MESHLET_CANDIDATE_COUNTER_OFFSET, -int(candidateOverflow));

  uint waveVisibleInstances = WaveActiveCountBits(visible);
  uint waveVisiblePrefix    = WavePrefixCountBits(visible);
  uint baseVisibleSlot      = 0;
  if (WaveIsFirstLane() && waveVisibleInstances > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_INSTANCES_COUNTER_OFFSET, waveVisibleInstances, baseVisibleSlot);

  baseVisibleSlot = WaveReadLaneFirst(baseVisibleSlot);

  if (visible)
  {
    uint visibleInstanceIdx = baseVisibleSlot + waveVisiblePrefix;

    // The late phase appends after the early instances within the same frame (the reset
    // between phases only restarts the visible-meshlet lists), so slots may reach up to
    // twice the instance count. The buffer is reserved accordingly in the uploader.
    if (visibleInstanceIdx < g_instanceCount * 2)
    {
      InstanceMatrices instanceMatrices;
      instanceMatrices.world = world;
      instanceMatrices.mvp   = mvp;
      g_visibleInstanceMatrices[visibleInstanceIdx] = instanceMatrices;

      uint startSlot = baseMeshletSlot + wavePrefixMeshlets;
      for (uint i = 0; i < localMeshletCount; ++i)
      {
        uint writeIndex = startSlot + i;

        if (writeIndex < g_frameData.maxVisibleMeshlets)
        {
          MeshletCandidate candidate;
          candidate.instanceIdx      = visibleInstanceIdx;
          candidate.globalMeshletIdx = activeLOD.meshletOffset + i;
          candidate.sourceInstanceIdx = globalInstanceIdx;

          uint globalMeshletIdx = candidate.globalMeshletIdx;
          Meshlet meshlet       = g_meshlets[globalMeshletIdx];

          candidate.vertexOffset   = meshlet.vertexOffset;
          candidate.triangleOffset = meshlet.triangleOffset;
          candidate.packedCounts   = (meshlet.vertexCount & 0xFF) |
                                   ((meshlet.triangleCount & 0xFF) << 8);
          candidate.materialIndex  = instanceMaterial;
          candidate.padding        = 0;

          g_meshletCandidates[writeIndex] = candidate;
        }
      }
    }
  }
}