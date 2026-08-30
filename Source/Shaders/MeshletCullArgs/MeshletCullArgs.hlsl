#include "SharedRenderTypes.h"
#include "SharedConstants.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

ByteAddressBuffer g_frameCounters : register(t0);
RWStructuredBuffer<DispatchIndirectArgs> g_indirectArgs : register(u0);

[numthreads(1, 1, 1)]
void CS()
{
  uint meshletCount = min(g_frameCounters.Load(MESHLET_CANDIDATE_COUNTER_OFFSET), g_frameData.maxVisibleMeshlets);
  g_indirectArgs[0].threadGroupCountX = (meshletCount + COMPUTE_GROUP_SIZE_X  - 1) / COMPUTE_GROUP_SIZE_X ;
  g_indirectArgs[0].threadGroupCountY = 1;
  g_indirectArgs[0].threadGroupCountZ = 1;
}