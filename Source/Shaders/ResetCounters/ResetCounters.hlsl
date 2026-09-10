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
  // Snapshot the early visible-instance count before the late phase appends after it;
  // the overlay subtracts it to display the late (frame-total) count. This pass runs strictly
  // between the phases, so the loaded value is the final early total.
  g_frameCounters.Store(
      EARLY_VISIBLE_INSTANCES_COUNTER_OFFSET,
      g_frameCounters.Load(VISIBLE_INSTANCES_COUNTER_OFFSET));
  g_frameCounters.Store(VISIBLE_MESHLETS_COUNTER_OFFSET, 0);
}