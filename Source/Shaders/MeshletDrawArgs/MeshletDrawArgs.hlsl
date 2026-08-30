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
  uint visibleMeshletCount = min(g_frameCounters.Load(VISIBLE_MESHLETS_COUNTER_OFFSET), g_frameData.maxVisibleMeshlets);
  
  if (visibleMeshletCount <= MAX_MS_DISPATCH_DIM)
  {
    g_indirectArgs[0].threadGroupCountX = visibleMeshletCount;
    g_indirectArgs[0].threadGroupCountY = 1;
    g_indirectArgs[0].threadGroupCountZ = 1;
  }
  else
  {
    uint groupX = MS_GROUP_X; 
    uint groupY = (visibleMeshletCount + groupX - 1) / groupX;
      
    g_indirectArgs[0].threadGroupCountX = groupX;
    g_indirectArgs[0].threadGroupCountY = groupY;
    g_indirectArgs[0].threadGroupCountZ = 1;
  }
}