// Engine wrapper for vendored FidelityFX-CACAO (External/FidelityFX-CACAO,
// MIT). Forwards to the stock entry point; resources are bound by our
// FrameGraph pass in the register order of ffx_cacao_bindings.hlsl.
#include "ffx_cacao.hlsl"

[numthreads(8, 8, 1)]
void CS(uint2 tid : SV_DispatchThreadID, uint2 gtid : SV_GroupThreadID)
{
  FFX_CACAO_PrepareDownsampledDepthsAndMips(tid, gtid);
}
