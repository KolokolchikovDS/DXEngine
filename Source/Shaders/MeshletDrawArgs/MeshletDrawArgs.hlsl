#include "SharedRenderTypes.h"
#include "SharedConstants.h"

ByteAddressBuffer g_frameCounters : register(t0);
RWStructuredBuffer<DispatchIndirectArgs> g_indirectArgs : register(u0);


[numthreads(1, 1, 1)]
void CS()
{
  uint visibleMeshletCount = g_frameCounters.Load(VISIBLE_MESHLETS_COUNTER_OFFSET);
  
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