#include "SharedConstants.h"

RWByteAddressBuffer g_frameCounters : register(u0);

[numthreads(1, 1, 1)]
void CS()
{
  g_frameCounters.Store(VISIBLE_INSTANCES_COUNTER_OFFSET, 0);
  g_frameCounters.Store(MESHLET_CANDIDATE_COUNTER_OFFSET, 0);
  g_frameCounters.Store(VISIBLE_MESHLETS_COUNTER_OFFSET, 0);
  g_frameCounters.Store(TRIANGLES_COUNTER_OFFSET, 0);
  g_frameCounters.Store(VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET, 0);
}