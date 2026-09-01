#include "SharedRenderTypes.h"
#include "SharedConstants.h"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

ByteAddressBuffer g_frameCounters : register(t0);
RWStructuredBuffer<DispatchIndirectArgs> g_indirectArgs : register(u0);


void writeDispatchArgs(uint meshletCount, inout DispatchIndirectArgs args)
{
  if (meshletCount <= MAX_MS_DISPATCH_DIM)
  {
    args.threadGroupCountX = meshletCount;
    args.threadGroupCountY = 1;
    args.threadGroupCountZ = 1;
  }
  else
  {
    uint groupX = MS_GROUP_X;
    uint groupY = (meshletCount + groupX - 1) / groupX;

    args.threadGroupCountX = groupX;
    args.threadGroupCountY = groupY;
    args.threadGroupCountZ = 1;
  }
}

[numthreads(1, 1, 1)]
void CS()
{
  uint visibleMeshletCount          = min(g_frameCounters.Load(VISIBLE_MESHLETS_COUNTER_OFFSET), g_frameData.maxVisibleMeshlets);
  uint visibleTransparentMeshletCount = min(g_frameCounters.Load(VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET), g_frameData.maxVisibleMeshlets);

  writeDispatchArgs(visibleMeshletCount, g_indirectArgs[0]);
  writeDispatchArgs(visibleTransparentMeshletCount, g_indirectArgs[1]);
}