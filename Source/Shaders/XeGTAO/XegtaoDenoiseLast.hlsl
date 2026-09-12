#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "XegtaoCommon.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  GTAOConstants g_consts;
}

Texture2D<uint> g_srcWorkingAO : register(t0);
Texture2D<lpfloat> g_srcWorkingEdges : register(t1);
SamplerState g_pointClamp : register(s0);
RWTexture2D<uint> g_outFinalAO : register(u0);

// Last denoise pass (applies the final value power + packing scale):
// dispatch (width / 2 + 7) / 8, (height + 7) / 8.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint2 pixCoordBase = dtid.xy * uint2(2, 1);

  uint outWidth  = 0;
  uint outHeight = 0;
  g_outFinalAO.GetDimensions(outWidth, outHeight);
  if (pixCoordBase.x >= outWidth || pixCoordBase.y >= outHeight)
    return;

  XeGTAO_Denoise(
      pixCoordBase, g_consts, g_srcWorkingAO, g_srcWorkingEdges,
      g_pointClamp, g_outFinalAO, true);
}
