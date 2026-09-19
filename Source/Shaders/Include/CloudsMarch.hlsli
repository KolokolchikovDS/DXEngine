#include "EngineSettings.h"
#include <Include/Atmosphere.hlsli>
#include <Include/Clouds.hlsli>

// The march needs the atmosphere tables (the sun light through the air above the cloud, and the
// ambient the medium gathers), so a shader that opts out of the multiple scattering input cannot
// use it: the shadow map walks its columns with cloudSunTransmittance instead.
// Everything a march of the layer needs from outside: the fields it walks and the tables it reads.
struct CloudResources
{
  Texture3D<float4> shapeNoise;
  Texture3D<float4> detailNoise;
  Texture2D<float4> weatherMap;
  Texture2D<float4> atmosphereTransmittance;
  SamplerState linearWrap;
  SamplerState linearClamp;
};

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

// March the layer along one ray. What comes back is the light the clouds scatter toward the camera
// in rgb - scaled by the sun's illuminance and dimmed by the air between the camera and them - and,
// in alpha, the factor everything behind them keeps, so that the caller composites the two with a
// single multiply-add. A ray that misses the layer, or that only reaches it beyond
// CLOUDS_MAX_DISTANCE_KM, comes back as the identity: nothing scattered, nothing taken away.
// `sceneDistanceKm` is where the march stops because the scene is in the way (1e6 for a ray with
// nothing in front of it) and `marchOffset` the dither inside the first step, in [0, 1). The middle
// of the marched stretch comes back in `midDistanceKm` for callers that keep a history of frames.
float4 cloudRayMarch(CloudResources resources,
                     float3 planetPosition,
                     float3 rayDirection,
                     float3 sunDirection,
                     AtmosphereParameters atmosphere,
                     float sceneDistanceKm,
                     uint stepCount,
                     uint lightStepCount,
                     float marchOffset,
                     out float midDistanceKm)
{
  midDistanceKm = 0.0f;

  float entryDistance = 0.0f;
  float exitDistance  = 0.0f;
  if (!cloudLayerInterval(planetPosition,
                          rayDirection,
                          ATMOSPHERE_BOTTOM_RADIUS_KM + CLOUDS_LAYER_BOTTOM_KM,
                          ATMOSPHERE_BOTTOM_RADIUS_KM + CLOUDS_LAYER_TOP_KM,
                          entryDistance,
                          exitDistance))
    return float4(0.0f, 0.0f, 0.0f, 1.0f);

  const float marchStart = max(entryDistance, 0.0f);
  const float marchEnd   = min(min(exitDistance, sceneDistanceKm), CLOUDS_MAX_DISTANCE_KM);
  if (marchEnd <= marchStart || marchStart >= CLOUDS_MAX_DISTANCE_KM)
    return float4(0.0f, 0.0f, 0.0f, 1.0f);

  // The caller that keeps a history of its frames reprojects with this: the middle of the marched
  // stretch is where the accumulated transmittance actually sits.
  midDistanceKm = 0.5f * (marchStart + marchEnd);

  const CloudColumn column = cloudColumn(planetToWorldPosition(planetPosition + rayDirection * marchStart),
                                         resources.weatherMap,
                                         resources.linearWrap);

  const float stepLength = (marchEnd - marchStart) / float(stepCount);
  const float phaseValue = cloudPhaseValue(dot(rayDirection, sunDirection));

  float3 scattering   = 0.0f;
  float transmittance = 1.0f;
  float distance      = marchStart + stepLength * marchOffset;

  for (uint step = 0; step < stepCount; ++step, distance += stepLength)
  {
    if (transmittance < CLOUDS_TRANSMITTANCE_EPSILON)
      break;

    const float3 samplePosition = planetPosition + rayDirection * distance;
    const float density = cloudDensity(column,
                                       cloudHeightFraction(samplePosition),
                                       planetToWorldPosition(samplePosition),
                                       resources.shapeNoise,
                                       resources.detailNoise,
                                       resources.linearWrap,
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
    const float3 transmittanceToSun = sampleTransmittanceLut(resources.atmosphereTransmittance, resources.linearClamp,
                                                             atmosphere, sampleHeight, sunZenithCosAngle);
    const float3 sunLight = transmittanceToSun *
                            cloudSunTransmittance(column, samplePosition, sunDirection, resources.shapeNoise,
                                                  resources.detailNoise, resources.linearWrap, lightStepCount) *
                            SUN_INTENSITY;

    // Light the medium gathers from the sky and from its own neighbourhood, instead of its own
    // multiple scattering (see CLOUDS_AMBIENT).
    const float3 ambient = sampleMultipleScattering(atmosphere, resources.linearClamp, samplePosition, sunZenithCosAngle) *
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
  return float4(airTransmittance * scattering, 1.0f - airTransmittanceScalar * (1.0f - transmittance));
}
