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
RWTexture2D<uint> g_outWorkingAO : register(u0);

// Second spatial denoise iteration (soft = 3 passes total): reads the pong
// buffer written by XegtaoDenoise and writes back to the AO buffer, which
// XegtaoDenoiseLast then consumes. 2 horizontal pixels per thread:
// dispatch (width / 2 + 7) / 8, (height + 7) / 8.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint2 pixCoordBase = dtid.xy * uint2(2, 1);

  uint outWidth  = 0;
  uint outHeight = 0;
  g_outWorkingAO.GetDimensions(outWidth, outHeight);
  if (pixCoordBase.x >= outWidth || pixCoordBase.y >= outHeight)
    return;

  XeGTAO_Denoise(
      pixCoordBase, g_consts, g_srcWorkingAO, g_srcWorkingEdges,
      g_pointClamp, g_outWorkingAO, false);
}
