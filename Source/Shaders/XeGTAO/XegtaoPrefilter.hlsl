#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "XegtaoCommon.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  GTAOConstants g_consts;
}

Texture2D<float> g_srcRawDepth : register(t0);
SamplerState g_pointClamp : register(s0);
RWTexture2D<lpfloat> g_outDepth0 : register(u0);
RWTexture2D<lpfloat> g_outDepth1 : register(u1);
RWTexture2D<lpfloat> g_outDepth2 : register(u2);
RWTexture2D<lpfloat> g_outDepth3 : register(u3);
RWTexture2D<lpfloat> g_outDepth4 : register(u4);

// Each thread computes a 2x2 block: dispatch (width + 15) / 16, (height + 15) / 16.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID, uint3 gtid : SV_GroupThreadID)
{
  XeGTAO_PrefilterDepths16x16(
      dtid.xy, gtid.xy, g_consts, g_srcRawDepth, g_pointClamp,
      g_outDepth0, g_outDepth1, g_outDepth2, g_outDepth3, g_outDepth4);
}
