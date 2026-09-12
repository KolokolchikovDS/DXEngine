// Engine wrapper for vendored FidelityFX-CACAO (External/FidelityFX-CACAO,
// MIT). QUALITY_HIGH runs this entry 4 times with per-pass constants
// (PassIndex 0..3) and per-slice depth/AO views.
#include "ffx_cacao.hlsl"

[numthreads(8, 8, 1)]
void CS(uint2 coord : SV_DispatchThreadID)
{
  FFX_CACAO_GenerateQ2(coord);
}
