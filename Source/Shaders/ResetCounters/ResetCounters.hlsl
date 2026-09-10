#include "SharedConstants.h"

RWByteAddressBuffer g_frameCounters : register(u0);

[numthreads(1, 1, 1)]
void CS()
{
  // The late phase appends its instances/candidates after the early ones so the update
  // phase can still re-test the early-pass meshlets against the final HZB.
  // Only the opaque visible list is restarted here: the late opaque draw contains exactly
  // the newly visible meshlets, while the transparent list accumulates early + late and is
  // drawn once after all opaque (alpha blending is order-dependent, so transparents must
  // never blend before the late opaque pass overwrites them).
  g_frameCounters.Store(VISIBLE_MESHLETS_COUNTER_OFFSET, 0);
}