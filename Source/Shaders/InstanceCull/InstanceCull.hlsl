#include "SharedRenderTypes.h"
#include "GraphicConfig.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_instanceCount;
};

StructuredBuffer<FrameData> g_frameData : register(t0);
StructuredBuffer<MonitorData> g_monitorData : register(t1);
StructuredBuffer<InstancedBatchPayload> g_instancedBatchPayload : register(t2);
StructuredBuffer<InstanceData> g_instanceData : register(t3);
StructuredBuffer<MeshLod> g_meshLods : register(t4);
StructuredBuffer<Meshlet> g_meshlets : register(t5);

RWByteAddressBuffer g_frameCounters : register(u0);
RWStructuredBuffer<MeshletCandidate> g_meshletCandidates : register(u1);


[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS(uint dtid : SV_DispatchThreadID)
{
  uint globalInstanceIdx = dtid;

  bool isValidThread     = globalInstanceIdx < g_instanceCount;
  bool visible           = false;
  uint localMeshletCount = 0;

  uint batchIndex   = 0;
  MeshLod activeLOD = (MeshLod)0;

  [flatten] if (isValidThread)
  {
    InstanceData instanceData            = g_instanceData[globalInstanceIdx];
    FrameData frameData                  = g_frameData[0];
    FrustumData frustum                  = frameData.frustum;
    uint2 resolution                     = g_monitorData[0].resolution;
    float4x4 world                       = instanceData.world;
    batchIndex                           = instanceData.batchIndex;
    InstancedBatchPayload instancedBatch = g_instancedBatchPayload[batchIndex];
    float maxScale                       = getMaxScale(world);

    float4 meshCenterLocal = float4(instancedBatch.meshBounds.xyz, 1.0f);
    float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
    float meshRadius       = instancedBatch.meshBounds.w * maxScale;
    float4 meshSphere      = float4(meshCenterWorld, meshRadius);
    float pixelRadiusClip  = calcPixelRadiusClip(meshSphere, frameData.viewProj, resolution);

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
          frameData.proj,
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

        g_meshletCandidates[writeIndex] = candidate;
      }
    }
  }
}