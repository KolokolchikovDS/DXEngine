#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Utils.hlsli>

Texture2D<float4> g_sceneColor : register(t0);
RWTexture2D<float4> g_sceneColorCopy : register(u0);

// The transmissive materials sample what is behind them by screen uv, so the opaque frame has to be
// readable while the transparent list is being drawn into the scene color itself.
[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_sceneColorCopy.GetDimensions(width, height);
  if (dtid.x >= width || dtid.y >= height)
    return;

  g_sceneColorCopy[dtid.xy] = g_sceneColor[dtid.xy];
}
