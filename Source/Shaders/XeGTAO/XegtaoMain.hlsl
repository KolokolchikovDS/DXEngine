#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "XegtaoCommon.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  GTAOConstants g_consts;
}

Texture2D<lpfloat> g_srcWorkingDepth : register(t0);
Texture2D<float4> g_srcNormals : register(t1);
SamplerState g_pointClamp : register(s0);
RWTexture2D<uint> g_outWorkingAO : register(u0);
RWTexture2D<unorm float> g_outWorkingEdges : register(u1);

// Medium preset (2 slices x 2 steps); dispatch (width + 7) / 8, (height + 7) / 8.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint2 pixCoord = dtid.xy;

  uint outWidth  = 0;
  uint outHeight = 0;
  g_outWorkingAO.GetDimensions(outWidth, outHeight);
  if (pixCoord.x >= outWidth || pixCoord.y >= outHeight)
    return;

  XeGTAO_MainPass(
      pixCoord, 2, 2,
      (lpfloat2)xegtaoSpatioTemporalNoise(pixCoord),
      (lpfloat3)xegtaoLoadNormal(g_srcNormals, int2(pixCoord)),
      g_consts, g_srcWorkingDepth, g_pointClamp,
      g_outWorkingAO, g_outWorkingEdges);
}
