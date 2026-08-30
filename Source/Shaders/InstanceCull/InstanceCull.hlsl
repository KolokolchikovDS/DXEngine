#include "SharedRenderTypes.h"
#include "GraphicConfig.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_instanceCount;
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

StructuredBuffer<InstancedBatch> g_instancedBatchPayload : register(t0);
StructuredBuffer<InstanceData> g_instanceData : register(t1);
StructuredBuffer<MeshLod> g_meshLods : register(t2);
StructuredBuffer<Meshlet> g_meshlets : register(t3);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletCandidate> g_meshletCandidates : register(u1);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint globalInstanceIdx = dtid;

  bool isValidThread     = globalInstanceIdx < g_instanceCount;
  bool visible           = false;
  uint localMeshletCount = 0;
  uint instanceMaterial  = 0;

  MeshLod activeLOD = (MeshLod)0;

  [flatten] if (isValidThread)
  {
    InstanceData instanceData            = g_instanceData[globalInstanceIdx];
    FrustumData frustum                  = g_frameData.camera.frustum;
    uint2 resolution                     = g_frameData.resolution;
    CameraData camera                    = g_frameData.camera;
    float4x4 world                       = instanceData.world;
    uint batchIndex                      = instanceData.batchIndex;
    InstancedBatch instancedBatch = g_instancedBatchPayload[batchIndex];
    instanceMaterial                     = instancedBatch.materialIndex;
    float maxScale                       = getMaxScale(world);

    float4 meshCenterLocal = float4(instancedBatch.meshBounds.xyz, 1.0f);
    float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
    float meshRadius       = instancedBatch.meshBounds.w * maxScale;
    float4 meshSphere      = float4(meshCenterWorld, meshRadius);
    float pixelRadiusClip  = calcPixelRadiusClip(meshSphere, camera.viewProj, resolution);

    visible = visibleFrustumSphere(meshSphere, frustum.sphere);
    visible = visible && visibleFrustumPlanes(meshSphere, frustum);
    visible = visible && visibleSubPixel(pixelRadiusClip, VISIBLE_INSTANCE_PIXEL_THRESHOLD);

    [flatten] if (visible)
    {
      float dist  = distance(frustum.cone.tip, meshCenterWorld);
      uint lodIdx = selectLOD(
          instancedBatch.lodsOffset,
          instancedBatch.lodsCount,
          dist,
          maxScale,
          camera.proj,
          resolution,
          g_meshLods);

      activeLOD         = g_meshLods[instancedBatch.lodsOffset + lodIdx];
      localMeshletCount = activeLOD.meshletCount;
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

  uint waveVisibleInstances = WaveActiveCountBits(visible);
  if (WaveIsFirstLane() && waveVisibleInstances > 0)
    g_frameCounters.InterlockedAdd(VISIBLE_INSTANCES_COUNTER_OFFSET, waveVisibleInstances);

  if (visible)
  {
    uint startSlot = baseMeshletSlot + wavePrefixMeshlets;
    for (uint i = 0; i < localMeshletCount; ++i)
    {
      uint writeIndex = startSlot + i;

      if (writeIndex < MAX_VISIBLE_MESHLETS)
      {
        MeshletCandidate candidate;
        candidate.globalInstanceIdx = globalInstanceIdx;
        candidate.globalMeshletIdx  = activeLOD.meshletOffset + i;

        uint globalMeshletIdx = candidate.globalMeshletIdx;
        Meshlet meshlet       = g_meshlets[globalMeshletIdx];

        candidate.vertexOffset   = meshlet.vertexOffset;
        candidate.triangleOffset = meshlet.triangleOffset;
        candidate.packedCounts   = (meshlet.vertexCount & 0xFF) |
                                 ((meshlet.triangleCount & 0xFF) << 8);
        candidate.materialIndex  = instanceMaterial;

        g_meshletCandidates[writeIndex] = candidate;
      }
    }
  }
}