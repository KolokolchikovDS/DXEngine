#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include <Include/Atmosphere.hlsli>
#include <Include/Clouds.hlsli>
#include <Include/Hash.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

// Atmosphere.hlsli declares the multiple scattering table at t1 whenever a shader does not opt out
// of it: the clouds read it as the ambient light of the medium, so that register stays its own.
Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float> g_sceneDepth : register(t2);
Texture3D<float4> g_cloudNoiseShape : register(t3);
Texture3D<float4> g_cloudNoiseDetail : register(t4);
Texture2D<float4> g_cloudWeatherMap : register(t5);
SamplerState g_linearClampSampler : register(s0);
SamplerState g_pointClampSampler : register(s1);
SamplerState g_linearWrapSampler : register(s2);
RWTexture2D<float4> g_cloudsColor : register(u0);

// Two decorrelated values in [0, 1) per pixel from the R2 sequence: the offset of the march inside
// its first step and a per pixel rotation for the light march. Low discrepancy rather than random,
// so the dithering is even and stays put while the camera stands still.
float2 cloudPixelNoise(uint2 pixel)
{
  const float2 r2Sequence = float2(0.75487766624669276005f, 0.56984029099805326591f);
  return frac(r2Sequence * float(hash(pixel.x ^ (pixel.y << 16u)) & 0xFFFFu) + 0.5f);
}

// Transmittance of the air between the camera and the layer: the medium the aerial perspective
// integrates, over the one segment the clouds care about. The samples are quadratic in distance,
// which is where the haze lives - a grazing ray reaches the layer a hundred kilometers away, and
// evenly spaced samples would step right over the dense air in front of the camera.
float3 cloudAirTransmittance(float3 planetPosition, float3 rayDirection, float distanceKm, AtmosphereParameters atmosphere)
{
  if (distanceKm <= 0.0f)
    return 1.0f;

  float3 opticalDepth    = 0.0f;
  float previousDistance = 0.0f;
  for (uint sample = 0; sample < CLOUDS_AIR_TRANSMITTANCE_SAMPLES; ++sample)
  {
    const float endFraction = float(sample + 1) / float(CLOUDS_AIR_TRANSMITTANCE_SAMPLES);
    const float endDistance = distanceKm * endFraction * endFraction;
    const float stepLength  = endDistance - previousDistance;
    const float sampleDistance = 0.5f * (previousDistance + endDistance);
    previousDistance = endDistance;

    opticalDepth += sampleMedium(planetPosition + rayDirection * sampleDistance, atmosphere).extinction * stepLength;
  }
  return exp(-opticalDepth);
}

// The cloud march. It runs over the render size divided by CLOUDS_RESOLUTION_DIVISOR - it is the
// most expensive pass in the frame - and writes the light the clouds scatter toward the camera in
// rgb together with, in alpha, the factor everything behind them is left with, so that the sky
// background composites the two with a single multiply-add.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_cloudsColor.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  // Debug views and the night look keep the flat background they have without clouds, exactly like
  // the sky background pass does.
  if (g_frameData.renderMode != RENDER_MODE_LIT)
  {
    g_cloudsColor[dispatchThreadId.xy] = float4(0.0f, 0.0f, 0.0f, 1.0f);
    return;
  }

  const float2 uv = (float2(dispatchThreadId.xy) + 0.5f) / float2(width, height);

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
  const float3 sunDirection   = sunDirectionFromFrame(g_frameData);
  const float3 planetPosition = worldToPlanetPosition(cameraPosition);

  // The layer is a shell between two spheres, and the camera can sit below it, inside it or above
  // it: the interval covers all three, and the march also stops at whatever the opaque passes drew.
  float entryDistance = 0.0f;
  float exitDistance  = 0.0f;
  const bool layerHit = cloudLayerInterval(planetPosition,
                                           rayDirection,
                                           ATMOSPHERE_BOTTOM_RADIUS_KM + CLOUDS_LAYER_BOTTOM_KM,
                                           ATMOSPHERE_BOTTOM_RADIUS_KM + CLOUDS_LAYER_TOP_KM,
                                           entryDistance,
                                           exitDistance);

  const float depth = g_sceneDepth.SampleLevel(g_pointClampSampler, uv, 0.0f);
  float sceneDistance = 1e6f;
  if (depth < 1.0f)
  {
    const float viewDepth    = viewDepthFromBuffer(depth, CAMERA_Z_NEAR, CAMERA_Z_FAR);
    const float3 viewForward = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);
    sceneDistance            = viewDepth / max(dot(rayDirection, viewForward), 1e-3f) * ATMOSPHERE_WORLD_TO_KM;
  }

  const float marchStart = max(entryDistance, 0.0f);
  const float marchEnd   = min(min(exitDistance, sceneDistance), CLOUDS_MAX_DISTANCE_KM);
  if (!layerHit || marchEnd <= marchStart || marchStart >= CLOUDS_MAX_DISTANCE_KM)
  {
    g_cloudsColor[dispatchThreadId.xy] = float4(0.0f, 0.0f, 0.0f, 1.0f);
    return;
  }

  const AtmosphereParameters atmosphere = atmosphereParameters();
  const CloudColumn column = cloudColumn(planetToWorldPosition(planetPosition + rayDirection * marchStart),
                                         g_cloudWeatherMap,
                                         g_linearWrapSampler);

  const float stepLength   = (marchEnd - marchStart) / float(CLOUDS_STEPS);
  const float2 pixelNoise  = cloudPixelNoise(dispatchThreadId.xy);
  const float phaseValue   = cloudPhaseValue(dot(rayDirection, sunDirection));

  float3 scattering   = 0.0f;
  float transmittance = 1.0f;
  float distance      = marchStart + stepLength * pixelNoise.x;

  for (uint step = 0; step < CLOUDS_STEPS; ++step, distance += stepLength)
  {
    if (transmittance < CLOUDS_TRANSMITTANCE_EPSILON)
      break;

    const float3 samplePosition = planetPosition + rayDirection * distance;
    const float density = cloudDensity(column,
                                       cloudHeightFraction(samplePosition),
                                       planetToWorldPosition(samplePosition),
                                       g_cloudNoiseShape,
                                       g_cloudNoiseDetail,
                                       g_linearWrapSampler,
                                       true);
    if (density <= 0.0f)
      continue;

    const float stepTransmittance = exp(-density * CLOUDS_EXTINCTION * stepLength);
    if (stepTransmittance >= 1.0f)
      continue;

    // Sun light that reaches the sample: through the cloud itself (the light march) and through the
    // atmosphere above it, which is the table the sky background reads as well - a low sun reddens
    // a cloud the same way it reddens the sky.
    const float sampleHeight      = length(samplePosition);
    const float sunZenithCosAngle = dot(sunDirection, samplePosition / sampleHeight);
    const float3 transmittanceToSun = sampleTransmittanceLut(g_atmosphereTransmittance, g_linearClampSampler,
                                                             atmosphere, sampleHeight, sunZenithCosAngle);
    const float3 sunLight = transmittanceToSun *
                            cloudSunTransmittance(column, samplePosition, sunDirection, g_cloudNoiseShape,
                                                  g_cloudNoiseDetail, g_linearWrapSampler) *
                            SUN_INTENSITY;

    // Light the medium gathers from the sky and from its own neighbourhood, instead of its own
    // multiple scattering (see CLOUDS_AMBIENT).
    const float3 ambient = sampleMultipleScattering(atmosphere, g_linearClampSampler, samplePosition, sunZenithCosAngle) *
                           (SUN_INTENSITY * CLOUDS_AMBIENT);

    // Powder: the light that scatters back out of the face it entered has shorter paths inside the
    // medium than the light that crosses it, which keeps a thin edge from reading as a solid block.
    const float powder = lerp(1.0f, 1.0f - exp(-density * CLOUDS_POWDER_SCALE), CLOUDS_POWDER_STRENGTH);

    scattering += transmittance * (sunLight * phaseValue * powder + ambient) * (1.0f - stepTransmittance);
    transmittance *= stepTransmittance;
  }

  // A ray that grazes the layer picks up a hundred kilometers of cloud along the way, and drawing
  // what a deck that far away contributes in full leaves a wall of white at the horizon. The layer
  // hands its share back to the sky as it recedes, and beyond CLOUDS_MAX_DISTANCE_KM the march does
  // not run at all.
  const float distanceFade = 1.0f - smoothstep(CLOUDS_FADE_DISTANCE_KM, CLOUDS_MAX_DISTANCE_KM, marchStart);
  scattering *= distanceFade;
  transmittance = lerp(1.0f, transmittance, distanceFade);

  // The air the ray crossed before the layer does not join in what the clouds scatter: it dims the
  // cloud light on its way to the eye and keeps its own share of what stands behind the layer.
  const float3 airTransmittance       = cloudAirTransmittance(planetPosition, rayDirection, marchStart, atmosphere);
  const float airTransmittanceScalar  = dot(airTransmittance, float3(1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f));

  g_cloudsColor[dispatchThreadId.xy] = float4(airTransmittance * scattering,
                                              1.0f - airTransmittanceScalar * (1.0f - transmittance));
}
