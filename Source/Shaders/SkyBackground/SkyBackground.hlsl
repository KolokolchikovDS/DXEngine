#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// The background only looks the tables up, so it does not need the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float4> g_atmosphereSkyView : register(t1);
Texture2D<float4> g_clouds : register(t2);
SamplerState g_linearClampSampler : register(s0);

struct SkyOutput
{
  float4 position : SV_POSITION;
  float3 farCorner : TEXCOORD0;
  float2 uv : TEXCOORD1;
};

// Fullscreen triangle at the far plane. Its vertices sit at the clip positions (-1,-1), (3,-1)
// and (-1,3): two of them are off screen, so their far plane point has to come from the same
// bilinear plane function the aerial perspective uses. Handing the corner of the screen edge to
// an off screen vertex instead stretches the whole frustum across the screen - the sky then
// shows a rotated, zoomed version of itself.
SkyOutput VS(uint vertexId : SV_VertexID)
{
  const float2 uv   = float2((vertexId << 1) & 2, vertexId & 2);
  const float2 clip = uv * 2.0f - 1.0f;

  // Screen space uv of this vertex (the screen y grows downwards, the frustum corners do not).
  const float2 screenUv = float2(clip.x * 0.5f + 0.5f, 0.5f - clip.y * 0.5f);

  SkyOutput output;
  output.position  = float4(clip, 1.0f, 1.0f);
  output.farCorner = farPlanePosition(g_frameData.renderCamera, screenUv);
  output.uv        = screenUv;
  return output;
}

float4 PS(SkyOutput input) : SV_TARGET
{
  // Debug views and the night look keep the flat background they had before.
  if (g_frameData.renderMode != RENDER_MODE_LIT)
    discard;

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(input.farCorner - cameraPosition);
  const float3 sunDirection   = normalize(-g_frameData.sun.directionAndIntensity.xyz);
  const float3 planetPosition = worldToPlanetPosition(cameraPosition);

  const AtmosphereParameters atmosphere = atmosphereParameters();

  // The sky table already holds every scattering order the approximation models, so the
  // background is a lookup plus the sun disk the table cannot resolve.
  const float2 skyViewUv   = skyViewLutUv(atmosphere, planetPosition, rayDirection, sunDirection);
  const float3 skyRadiance = g_atmosphereSkyView.SampleLevel(g_linearClampSampler, skyViewUv, 0.0f).rgb;

  // The tables are transfer functions per unit of sun illuminance, so this is what turns them
  // into radiance the tonemap can work with.
  const float illuminance = SUN_INTENSITY * ATMOSPHERE_SKY_INTENSITY;

  float3 color = skyRadiance * illuminance;
  color += sunDiskLuminance(atmosphere,
                            planetPosition,
                            rayDirection,
                            sunDirection,
                            illuminance,
                            g_atmosphereTransmittance,
                            g_linearClampSampler);

  // The cloud march ran before this pass: it holds the light the clouds scatter toward the camera
  // in rgb and, in alpha, what they leave of everything behind them. The composite is then the
  // physical one - the sky, dimmed by the clouds, plus the light they scattered on the way to the
  // eye - and where the ray met no cloud at all the buffer is the identity.
  const float4 clouds = g_clouds.SampleLevel(g_linearClampSampler, input.uv, 0.0f);
  color = color * clouds.a + clouds.rgb;

  return float4(color, 1.0f);
}
