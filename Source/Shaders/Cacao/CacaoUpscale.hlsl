// Engine wrapper for vendored FidelityFX-CACAO (External/FidelityFX-CACAO,
// MIT). Bilateral half->full upscale writes the shared SsaoHistory target,
// so lit draws and debug views consume every backend unchanged.
#include "ffx_cacao.hlsl"

[numthreads(8, 8, 1)]
void CS(int2 tid : SV_DispatchThreadID, uint2 gtid : SV_GroupThreadID, uint2 gid : SV_GroupID)
{
  FFX_CACAO_UpscaleBilateral5x5Smart(tid, gtid, gid);
}
