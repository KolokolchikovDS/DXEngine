#include "SharedConstants.h"

RWByteAddressBuffer g_frameCounters : register(u0);

[numthreads(1, 1, 1)]
void CS()
{
  // The late phase appends its instances/candidates after the early ones so the update
  // phase can still re-test the early-pass meshlets against the final HZB. Only the
  // per-pass visible-meshlet lists are restarted here; the late draw therefore contains
  // exactly the newly visible meshlets while the update sees early + late candidates.
  g_frameCounters.Store(VISIBLE_MESHLETS_COUNTER_OFFSET, 0);
  g_frameCounters.Store(VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET, 0);
}