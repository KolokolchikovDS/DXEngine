#include "SharedRenderTypes.h"


RWStructuredBuffer<DispatchIndirectArgs> g_indirectArgs : register(u0);

[numthreads(1, 1, 1)]
void CS()
{
  uint meshletCount = g_indirectArgs[0].meshletCandidateCount;
  g_indirectArgs[0].threadGroupCountX = (meshletCount + AS_GROUP_SIZE - 1) / AS_GROUP_SIZE;
  g_indirectArgs[0].threadGroupCountY = 1;
  g_indirectArgs[0].threadGroupCountZ = 1;
}