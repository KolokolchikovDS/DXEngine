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

// Two numbers the frame data does not carry: which frame this is (the dithering walks along with
// it) and whether the accumulated buffer of the last frames holds anything worth blending in.
cbuffer CloudPushConstants : register(b1)
{
  uint g_cloudFrameIndex;
  uint g_cloudHistoryValid;
}

// Atmosphere.hlsli declares the multiple scattering table at t1 whenever a shader does not opt out
// of it: the clouds read it as the ambient light of the medium, so that register stays its own.
Texture2D<float4> g_atmosphereTransmittance : register(t0);
Texture2D<float> g_sceneDepth : register(t2);
Texture3D<float4> g_cloudNoiseShape : register(t3);
Texture3D<float4> g_cloudNoiseDetail : register(t4);
Texture2D<float4> g_cloudWeatherMap : register(t5);
Texture2D<float4> g_cloudsHistory : register(t6);
SamplerState g_linearClampSampler : register(s0);
SamplerState g_pointClampSampler : register(s1);
SamplerState g_linearWrapSampler : register(s2);
RWTexture2D<float4> g_cloudsColor : register(u0);

// Offset of the march inside its first step, one value in [0, 1) per pixel. The golden ratio
// conjugate is what makes the sequence low discrepancy - consecutive values spread evenly over the
// step - and the pixel hash scatters the phase across the screen. It advances with the frame, so
// the temporal accumulation can average the dithering away instead of freezing it into the picture.
float cloudMarchOffset(uint2 pixel, uint frameIndex)
{
  const uint sequenceIndex = (hash(pixel.x ^ (pixel.y << 16u)) & 0x3FFu) + (frameIndex & 63u) * 1024u;
  return frac(float(sequenceIndex) * 0.75487766624669276005f + 0.5f);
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

// Where this pixel's ray met the layer, projected with the previous frame's camera: a cloud has no
// motion of its own, so the camera is the whole story of the reprojection.
float2 cloudHistoryUv(float3 planetPosition, float3 rayDirection, float distanceKm)
{
  const float3 worldPosition = planetToWorldPosition(planetPosition + rayDirection * distanceKm);
  const float4 previousClip  = mul(float4(worldPosition, 1.0f), g_frameData.prevRenderViewProj);
  if (previousClip.w <= 0.0f)
    return float2(-1.0f, -1.0f);

  const float2 previousNdc = previousClip.xy / previousClip.w;
  return float2(previousNdc.x * 0.5f + 0.5f, 0.5f - previousNdc.y * 0.5f);
}

// The cloud march. It runs over the render size divided by CLOUDS_RESOLUTION_DIVISOR - it is the
// most expensive pass in the frame - and writes the light the clouds scatter toward the camera in
// rgb together with, in alpha, the factor everything behind them is left with, so that the sky
// background composites the two with a single multiply-add. What it writes is blended with the
// accumulated buffer of the last frames - the march dithers its first step per pixel, and averaging
// that noise over a handful of frames is what turns the dithering into a smooth gradient.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  uint width  = 0;
  uint height = 0;
  g_cloudsColor.GetDimensions(width, height);
  if (any(dispatchThreadId.xy >= uint2(width, height)))
    return;

  // Debug views and the night look keep the flat background they have without clouds, exactly like
  // the sky background pass does. The history follows the identity, so a mode change clears it in
  // the frame it happens.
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
  const float phaseValue   = cloudPhaseValue(dot(rayDirection, sunDirection));

  float3 scattering   = 0.0f;
  float transmittance = 1.0f;
  float distance      = marchStart + stepLength * cloudMarchOffset(dispatchThreadId.xy, g_cloudFrameIndex);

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
  const float3 airTransmittance      = cloudAirTransmittance(planetPosition, rayDirection, marchStart, atmosphere);
  const float airTransmittanceScalar = dot(airTransmittance, float3(1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f));
  float4 current = float4(airTransmittance * scattering,
                          1.0f - airTransmittanceScalar * (1.0f - transmittance));

  // Blend what this frame found with what the last frames accumulated, looked up where the ray met
  // the layer back then. The transmittance is the depth of a cloud, so how far the two disagree is
  // how much of the history came from a cloud that is no longer on this ray.
  if (g_cloudHistoryValid != 0)
  {
    const float2 historyUv = cloudHistoryUv(planetPosition, rayDirection, 0.5f * (marchStart + marchEnd));
    if (all(historyUv >= 0.0f) && all(historyUv <= 1.0f))
    {
      const float4 history      = g_cloudsHistory.SampleLevel(g_linearClampSampler, historyUv, 0.0f);
      const float agreement     = 1.0f - saturate(abs(history.a - current.a) / CLOUDS_TEMPORAL_REJECTION);
      const float currentWeight = lerp(1.0f, CLOUDS_TEMPORAL_BLEND, agreement);
      current = lerp(history, current, currentWeight);
    }
  }

  g_cloudsColor[dispatchThreadId.xy] = current;
}
