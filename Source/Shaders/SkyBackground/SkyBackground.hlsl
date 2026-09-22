#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// The background only looks the tables up, so it does not need the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>
#include <Include/Clouds.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float4> g_atmosphereSkyView : register(t1);
Texture2D<float4> g_clouds : register(t2);
Texture2D<float> g_cloudShadowMap : register(t3);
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

// One level of the editor grid: the lines of `spacing` metres. Their width is measured in the pixels
// they land on, so they keep the same weight on screen at any distance, and the whole level fades by
// whichever direction the pixels compress first.
float gridLevel(float2 position, float spacing, float2 pixelFootprint)
{
  const float2 toLine    = abs(frac(position / spacing - 0.5f) - 0.5f) * spacing;
  const float2 inPixels  = toLine / max(pixelFootprint, 1e-3f);
  const float2 coverage  = 1.0f - smoothstep(GROUND_GRID_LINE_PIXELS * 0.5f, GROUND_GRID_LINE_PIXELS * 1.5f, inPixels);

  // Both directions fade together: across the view the floor compresses an order of magnitude slower
  // than it does into it, so a level that keeps the lines running away from the camera lit past the
  // point where the ones across them are gone turns the distance into a fan of lines to the horizon.
  const float  fade = 1.0f - smoothstep(0.0f, 1.0f, max(pixelFootprint.x, pixelFootprint.y) / spacing);
  return max(coverage.x, coverage.y) * fade;
}

float4 PS(SkyOutput input) : SV_TARGET
{
  // Debug views and the night look keep the flat background they had before: opaque, so the
  // deferred path (which never clears the scene color) has no stale slice behind. At night the flat
  // is dark (a white night sky would outshine the lamps); the debug views keep display white, which
  // is what the tonemap reads from a zero alpha.
  if (g_frameData.renderMode != RENDER_MODE_LIT)
  {
    if (g_frameData.renderMode == RENDER_MODE_NIGHT)
      return float4(NIGHT_SKY_LUMINANCE, NIGHT_SKY_LUMINANCE, NIGHT_SKY_LUMINANCE, 1.0f);
    return float4(1.0f, 1.0f, 1.0f, 0.0f);
  }

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(input.farCorner - cameraPosition);
  const float3 sunDirection   = normalize(-g_frameData.sun.directionAndIntensity.xyz);
  const float3 planetPosition = worldToPlanetPosition(cameraPosition);

  // The floor is one sided. A camera that fell under the ground plane looks at the back of it, and
  // the ground below the horizon is the ground the atmosphere draws there: leave the pixels of the
  // lower hemisphere to the background instead of hanging a floor over the camera.
  if (cameraPosition.y <= 0.0f && rayDirection.y <= 0.0f)
    discard;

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

  // The floor. Below the horizon the table holds the lit ground, which is where a scene stands: the
  // ray's hit on the plane at y = 0 is where the light on it and the shadow over it are read from.
  // It is drawn here rather than as geometry because it is the engine's own ground - every scene has
  // it, nothing has to be offset and the grid gives the image its scale.
  if (rayDirection.y < -1e-4f && cameraPosition.y > 0.0f)
  {
    const float  floorDistance  = -cameraPosition.y / rayDirection.y;
    const float3 floorPosition  = cameraPosition + rayDirection * floorDistance;
    const float2 pixelFootprint = fwidth(floorPosition.xz);

    // What the cloud layer takes out of the sun over this spot: the scene shading reads the same map.
    const float shadow = cloudLayerShadow(floorPosition,
                                          g_cloudShadowMap,
                                          g_linearClampSampler,
                                          float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ),
                                          g_frameData.cloudShadowExtent,
                                          g_frameData.cloudShadowsEnabled != 0);
    color *= shadow;

    const float minor = gridLevel(floorPosition.xz, GROUND_GRID_MINOR_METERS, pixelFootprint);
    const float major = gridLevel(floorPosition.xz, GROUND_GRID_MAJOR_METERS, pixelFootprint);
    color *= 1.0f - max(minor * 0.6f, major) * GROUND_GRID_LINE_DARKNESS;
  }

  return float4(color, 1.0f);
}
