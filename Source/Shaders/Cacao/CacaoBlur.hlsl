// Engine wrapper for vendored FidelityFX-CACAO (External/FidelityFX-CACAO,
// MIT). blurPassCount = 2 selects this entry, run 4 times (one per slice).
#include "ffx_cacao.hlsl"

[numthreads(16, 16, 1)]
void CS(uint2 tid : SV_GroupThreadID, uint2 gid : SV_GroupID)
{
  FFX_CACAO_EdgeSensitiveBlur2(tid, gid);
}
