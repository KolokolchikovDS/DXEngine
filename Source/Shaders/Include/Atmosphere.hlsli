// Shared physically based atmosphere: Rayleigh, Mie and ozone scattering in the style of
// Hillaire's "A Scalable and Production Ready Sky and Atmosphere Rendering Technique"
// (EGSR 2020). The parameterisation, the Earth coefficients and the multiple scattering
// approximation follow the reference implementation of that paper (MIT, Epic Games).
//
// Conventions: distances and positions are kilometers and planet centric - the ground sits at
// y = atmosphere.bottomRadius, which the lookup table passes use directly. Scattering
// coefficients are 1/km, and everything is evaluated per unit of sun illuminance: the tables
// hold transfer functions that the caller scales by its own sun intensity.

#ifndef ATMOSPHERE_HLSLI
#define ATMOSPHERE_HLSLI

#include "EngineSettings.h"

static const float c_atmospherePi = 3.14159265358979323846f;

// Half texel correction of a lookup table coordinate: tables are built from texel centers, so
// sampling them bilinearly needs the [0,1] range mapped onto the texel centers instead of the
// texel edges.
float fromUnitToSubUvs(float u, float resolution)
{
  return (u + 0.5f / resolution) * (resolution / (resolution + 1.0f));
}

float fromSubUvsToUnit(float u, float resolution)
{
  return (u - 0.5f / resolution) * (resolution / (resolution - 1.0f));
}

struct AtmosphereParameters
{
  float bottomRadius;
  float topRadius;
  float rayleighScaleHeight;
  float3 rayleighScattering;
  float mieScaleHeight;
  float3 mieScattering;
  float3 mieAbsorption;
  float miePhaseG;
  float3 ozoneAbsorption;
  float ozoneCenter;
  float ozoneWidth;
  float groundAlbedo;
};

AtmosphereParameters atmosphereParameters()
{
  AtmosphereParameters parameters;
  parameters.bottomRadius        = ATMOSPHERE_BOTTOM_RADIUS_KM;
  parameters.topRadius           = ATMOSPHERE_TOP_RADIUS_KM;
  parameters.rayleighScaleHeight = ATMOSPHERE_RAYLEIGH_SCALE_HEIGHT_KM;
  parameters.rayleighScattering  = float3(
      ATMOSPHERE_RAYLEIGH_SCATTERING_R,
      ATMOSPHERE_RAYLEIGH_SCATTERING_G,
      ATMOSPHERE_RAYLEIGH_SCATTERING_B);
  parameters.mieScaleHeight      = ATMOSPHERE_MIE_SCALE_HEIGHT_KM;
  parameters.mieScattering       = float3(ATMOSPHERE_MIE_SCATTERING, ATMOSPHERE_MIE_SCATTERING, ATMOSPHERE_MIE_SCATTERING);
  parameters.mieAbsorption       = float3(ATMOSPHERE_MIE_ABSORPTION, ATMOSPHERE_MIE_ABSORPTION, ATMOSPHERE_MIE_ABSORPTION);
  parameters.miePhaseG           = ATMOSPHERE_MIE_PHASE_G;
  parameters.ozoneAbsorption     = float3(
      ATMOSPHERE_OZONE_ABSORPTION_R,
      ATMOSPHERE_OZONE_ABSORPTION_G,
      ATMOSPHERE_OZONE_ABSORPTION_B);
  parameters.ozoneCenter         = ATMOSPHERE_OZONE_CENTER_KM;
  parameters.ozoneWidth          = ATMOSPHERE_OZONE_WIDTH_KM;
  parameters.groundAlbedo        = ATMOSPHERE_GROUND_ALBEDO;
  return parameters;
}

// Distance to the nearest intersection with the sphere, or -1 when the ray misses it.
float raySphereIntersectNearest(float3 origin, float3 direction, float3 sphereCenter, float sphereRadius)
{
  const float3 centerToOrigin = origin - sphereCenter;
  const float quadraticA       = dot(direction, direction);
  const float quadraticB       = 2.0f * dot(direction, centerToOrigin);
  const float quadraticC       = dot(centerToOrigin, centerToOrigin) - sphereRadius * sphereRadius;
  const float discriminant     = quadraticB * quadraticB - 4.0f * quadraticA * quadraticC;
  if (discriminant < 0.0f || quadraticA == 0.0f)
    return -1.0f;

  const float root = sqrt(discriminant);
  const float near = (-quadraticB - root) / (2.0f * quadraticA);
  const float far  = (-quadraticB + root) / (2.0f * quadraticA);
  if (near < 0.0f && far < 0.0f)
    return -1.0f;

  if (near < 0.0f)
    return max(0.0f, far);
  return max(0.0f, near);
}

struct MediumSample
{
  float3 rayleighScattering;
  float3 mieScattering;
  float3 scattering;
  float3 extinction;
};

// Air molecules and aerosols fade exponentially with altitude, ozone only absorbs and lives in
// a tent shaped layer between 10 and 40 km.
MediumSample sampleMedium(float3 planetPosition, AtmosphereParameters atmosphere)
{
  const float altitude = length(planetPosition) - atmosphere.bottomRadius;

  const float rayleighDensity = exp(-altitude / atmosphere.rayleighScaleHeight);
  const float mieDensity      = exp(-altitude / atmosphere.mieScaleHeight);
  const float ozoneDensity    = saturate(1.0f - abs(altitude - atmosphere.ozoneCenter) / atmosphere.ozoneWidth);

  MediumSample sample;
  sample.rayleighScattering = rayleighDensity * atmosphere.rayleighScattering;
  sample.mieScattering      = mieDensity * atmosphere.mieScattering;
  sample.scattering         = sample.rayleighScattering + sample.mieScattering;
  sample.extinction         = sample.scattering + mieDensity * atmosphere.mieAbsorption + ozoneDensity * atmosphere.ozoneAbsorption;
  return sample;
}

float rayleighPhase(float cosTheta)
{
  return (3.0f / (16.0f * c_atmospherePi)) * (1.0f + cosTheta * cosTheta);
}

// Cornette-Shanks, the Mie phase used by the reference: like Henyey-Greenstein, but with a
// better balance between forward and backward scattering. cosTheta is measured between the
// view ray and the direction to the sun, so a forward peak lands on the sun.
float cornetteShanksMiePhase(float g, float cosTheta)
{
  const float scale       = 3.0f / (8.0f * c_atmospherePi) * (1.0f - g * g) / (2.0f + g * g);
  const float denominator = 1.0f + g * g - 2.0f * g * cosTheta;
  return scale * (1.0f + cosTheta * cosTheta) / pow(max(denominator, 1e-4f), 1.5f);
}

// The higher scattering orders of the atmosphere are almost uniform in direction, so the
// multiple scattering table is built with this phase instead of the two above.
float isotropicPhase()
{
  return 1.0f / (4.0f * c_atmospherePi);
}

// Transmittance table parameterisation from Bruneton 2017: x re-maps the distance to the top of
// the atmosphere over its valid range, y the altitude, both compressed toward the horizon where
// the gradients are. The table is indexed by (view zenith cosine, height).
void lutTransmittanceParamsToUv(AtmosphereParameters atmosphere, float viewHeight, float viewZenithCosAngle, out float2 uv)
{
  const float atmosphereHeight = sqrt(atmosphere.topRadius * atmosphere.topRadius - atmosphere.bottomRadius * atmosphere.bottomRadius);
  const float radius           = sqrt(max(0.0f, viewHeight * viewHeight - atmosphere.bottomRadius * atmosphere.bottomRadius));

  const float zenithCosSquared = viewZenithCosAngle * viewZenithCosAngle;
  const float discriminant     = viewHeight * viewHeight * (zenithCosSquared - 1.0f) + atmosphere.topRadius * atmosphere.topRadius;
  const float distanceToTop  = max(0.0f, -viewHeight * viewZenithCosAngle + sqrt(max(0.0f, discriminant)));
  const float distanceMin    = atmosphere.topRadius - viewHeight;
  const float distanceMax    = radius + atmosphereHeight;
  uv = float2((distanceToTop - distanceMin) / (distanceMax - distanceMin), radius / atmosphereHeight);
}

void uvToLutTransmittanceParams(AtmosphereParameters atmosphere, out float viewHeight, out float viewZenithCosAngle, float2 uv)
{
  const float atmosphereHeight = sqrt(atmosphere.topRadius * atmosphere.topRadius - atmosphere.bottomRadius * atmosphere.bottomRadius);
  const float radius           = atmosphereHeight * uv.y;
  viewHeight                   = sqrt(radius * radius + atmosphere.bottomRadius * atmosphere.bottomRadius);

  const float distanceMin = atmosphere.topRadius - viewHeight;
  const float distanceMax = radius + atmosphereHeight;
  const float distance      = distanceMin + uv.x * (distanceMax - distanceMin);
  const float distanceRatio = atmosphereHeight * atmosphereHeight - radius * radius - distance * distance;
  viewZenithCosAngle        = distance == 0.0f ? 1.0f : distanceRatio / (2.0f * viewHeight * distance);
  viewZenithCosAngle        = clamp(viewZenithCosAngle, -1.0f, 1.0f);
}

float3 sampleTransmittanceLut(
    Texture2D<float4> transmittanceLut,
    SamplerState linearClamp,
    AtmosphereParameters atmosphere,
    float viewHeight,
    float viewZenithCosAngle)
{
  float2 uv;
  lutTransmittanceParamsToUv(atmosphere, viewHeight, viewZenithCosAngle, uv);
  return transmittanceLut.SampleLevel(linearClamp, uv, 0.0f).rgb;
}

// Optical depth along a ray, the quantity the transmittance table stores: only extinction
// contributes, so this needs no other lookup.
float3 integrateOpticalDepth(float3 planetPosition, float3 rayDirection, AtmosphereParameters atmosphere, uint samples, float maxDistance)
{
  const float3 planetCenter      = float3(0.0f, 0.0f, 0.0f);
  const float groundDistance     = raySphereIntersectNearest(planetPosition, rayDirection, planetCenter, atmosphere.bottomRadius);
  const float atmosphereDistance = raySphereIntersectNearest(planetPosition, rayDirection, planetCenter, atmosphere.topRadius);
  if (atmosphereDistance < 0.0f)
    return float3(0.0f, 0.0f, 0.0f);

  const float marchDistance = min(groundDistance >= 0.0f ? min(groundDistance, atmosphereDistance) : atmosphereDistance, maxDistance);

  float3 opticalDepth    = 0.0f;
  float previousDistance = 0.0f;
  for (uint sample = 0; sample < samples; ++sample)
  {
    const float distance = marchDistance * (float(sample) + ATMOSPHERE_SAMPLE_SEGMENT) / float(samples);
    const float stepLength = distance - previousDistance;
    previousDistance       = distance;
    opticalDepth += sampleMedium(planetPosition + distance * rayDirection, atmosphere).extinction * stepLength;
  }
  return opticalDepth;
}

struct SingleScatteringResult
{
  float3 luminance;            // in-scattered luminance per unit of sun illuminance
  float3 opticalDepth;
  float3 transmittance;
  float3 multiScatteringAsOne; // f_ms of the paper: energy scattered per unit of isotropic illuminance
};

// Single scattering march along a ray, plus the light bounced off the ground and the f_ms term
// the multiple scattering table is built from. The caller scales the result by its sun
// intensity. Transmittance toward the sun comes from the table, which is what keeps a second
// march per sample out of the inner loop.
SingleScatteringResult integrateScatteredLuminance(
    float3 planetPosition,
    float3 rayDirection,
    float3 sunDirection,
    AtmosphereParameters atmosphere,
    bool groundBounce,
    bool mieRayleighPhase,
    uint sampleCount,
    float maxDistance,
    Texture2D<float4> transmittanceLut,
    SamplerState linearClamp)
{
  SingleScatteringResult result;
  result.luminance             = 0.0f;
  result.opticalDepth          = 0.0f;
  result.transmittance         = 1.0f;
  result.multiScatteringAsOne  = 0.0f;

  const float3 planetCenter      = float3(0.0f, 0.0f, 0.0f);
  const float groundDistance     = raySphereIntersectNearest(planetPosition, rayDirection, planetCenter, atmosphere.bottomRadius);
  const float atmosphereDistance = raySphereIntersectNearest(planetPosition, rayDirection, planetCenter, atmosphere.topRadius);
  if (atmosphereDistance < 0.0f)
    return result;

  const float marchDistance = min(groundDistance >= 0.0f ? min(groundDistance, atmosphereDistance) : atmosphereDistance, maxDistance);

  float miePhaseValue      = isotropicPhase();
  float rayleighPhaseValue = isotropicPhase();
  if (mieRayleighPhase)
  {
    const float phaseCosTheta = dot(sunDirection, rayDirection);
    miePhaseValue             = cornetteShanksMiePhase(atmosphere.miePhaseG, phaseCosTheta);
    rayleighPhaseValue        = rayleighPhase(phaseCosTheta);
  }

  float3 luminance        = 0.0f;
  float3 throughput       = 1.0f;
  float previousDistance  = 0.0f;
  for (uint sample = 0; sample < sampleCount; ++sample)
  {
    const float distance       = marchDistance * (float(sample) + ATMOSPHERE_SAMPLE_SEGMENT) / float(sampleCount);
    const float stepLength     = distance - previousDistance;
    previousDistance           = distance;

    const float3 samplePosition = planetPosition + distance * rayDirection;
    const MediumSample medium   = sampleMedium(samplePosition, atmosphere);
    const float3 sampleTransmittance = exp(-medium.extinction * stepLength);
    result.opticalDepth += medium.extinction * stepLength;

    const float sampleHeight         = length(samplePosition);
    const float3 upVector            = samplePosition / sampleHeight;
    const float sunZenithCosAngle    = dot(sunDirection, upVector);
    const float3 transmittanceToSun  = sampleTransmittanceLut(transmittanceLut, linearClamp, atmosphere, sampleHeight, sunZenithCosAngle);
    const float planetShadowDistance = raySphereIntersectNearest(samplePosition, sunDirection, planetCenter, atmosphere.bottomRadius);
    const float planetShadow         = planetShadowDistance >= 0.0f ? 0.0f : 1.0f;

    const float3 phaseTimesScattering = medium.rayleighScattering * rayleighPhaseValue + medium.mieScattering * miePhaseValue;
    const float3 inScattered          = planetShadow * transmittanceToSun * phaseTimesScattering;

    // Integrate the segment analytically (Frostbite's trick) instead of throughput * S * step:
    // it stays stable when the extinction is large enough for a step to be optically thick.
    luminance += throughput * (inScattered - inScattered * sampleTransmittance) / medium.extinction;

    // f_ms numerator: the energy that would be scattered toward the sample by an isotropic
    // environment of unit luminance.
    result.multiScatteringAsOne += throughput * (medium.scattering - medium.scattering * sampleTransmittance) / medium.extinction;

    throughput *= sampleTransmittance;
  }

  if (groundBounce && groundDistance > 0.0f && groundDistance <= marchDistance)
  {
    // Light bounced off the planet, which is a purely diffuse albedo term.
    const float3 groundPosition  = planetPosition + groundDistance * rayDirection;
    const float groundHeight     = length(groundPosition);
    const float3 groundUp        = groundPosition / groundHeight;
    const float groundSunCosAngle = dot(sunDirection, groundUp);

    const float3 transmittanceToSun = sampleTransmittanceLut(transmittanceLut, linearClamp, atmosphere, groundHeight, groundSunCosAngle);
    const float sunAmount           = saturate(groundSunCosAngle);
    luminance += transmittanceToSun * throughput * sunAmount * atmosphere.groundAlbedo / c_atmospherePi;
  }

  result.luminance     = luminance;
  result.transmittance = throughput;
  return result;
}

#endif
