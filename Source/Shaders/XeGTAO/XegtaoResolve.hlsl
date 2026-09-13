#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "XegtaoCommon.hlsli"

// Decodes the final GTAO visibility (uint = visibility * 255; the last
// denoise pass already divided out the 1.5 packing scale) into the shared
// SSAO history target, so the lit draws and the debug views consume either
// backend without changes. Dispatch (width + 7) / 8, (height + 7) / 8.
Texture2D<uint> g_srcFinalAO : register(t0);
RWTexture2D<float> g_ssaoHistory : register(u0);

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint historyWidth  = 0;
  uint historyHeight = 0;
  g_ssaoHistory.GetDimensions(historyWidth, historyHeight);
  if (dtid.x >= historyWidth || dtid.y >= historyHeight)
    return;

  uint packedAo = g_srcFinalAO[dtid.xy];
  g_ssaoHistory[dtid.xy] = saturate(float(packedAo) / 255.0f);
}
