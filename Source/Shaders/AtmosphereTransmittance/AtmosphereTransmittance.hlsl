#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// Only the optical depth matters here, so the atmosphere include drops the multiple scattering
// input (see the header).
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

RWTexture2D<float4> g_atmosphereTransmittance : register(u0);

// Transmittance table: the fraction of sunlight that survives the trip to the top of the
// atmosphere, stored per (height, view zenith cosine). It is sun independent, so it is built
// once and then only read - by the multiple scattering pass below and by everything that
// marches the atmosphere.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_atmosphereTransmittance.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  const AtmosphereParameters atmosphere = atmosphereParameters();
  const float2 uv                       = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);

  float viewHeight          = 0.0f;
  float viewZenithCosAngle  = 0.0f;
  uvToLutTransmittanceParams(atmosphere, viewHeight, viewZenithCosAngle, uv);

  const float3 planetPosition = float3(0.0f, viewHeight, 0.0f);
  const float3 rayDirection   = float3(sqrt(saturate(1.0f - viewZenithCosAngle * viewZenithCosAngle)), viewZenithCosAngle, 0.0f);

  const float3 opticalDepth = integrateOpticalDepth(
      planetPosition, rayDirection, atmosphere, ATMOSPHERE_TRANSMITTANCE_SAMPLES, ATMOSPHERE_MAX_DISTANCE_KM);

  g_atmosphereTransmittance[dispatchThreadId.xy] = float4(exp(-opticalDepth), 1.0f);
}
