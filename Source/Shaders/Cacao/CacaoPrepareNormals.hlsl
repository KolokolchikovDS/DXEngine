// Engine wrapper for vendored FidelityFX-CACAO (External/FidelityFX-CACAO,
// MIT). Normals come from our SceneNormals target (already view-space).
#include "ffx_cacao.hlsl"

[numthreads(8, 8, 1)]
void CS(uint2 tid : SV_DispatchThreadID)
{
  FFX_CACAO_PrepareDownsampledNormalsFromInputNormals(tid);
}
