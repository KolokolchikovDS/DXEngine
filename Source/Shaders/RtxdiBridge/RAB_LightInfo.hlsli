// RAB_LightInfo.hlsli — the light of the light buffer, and the one thing the resampling needs from it:
// the ability to sample it against a surface from nothing but two random numbers.
//
// The engine publishes three light types (SharedRenderTypes.h): a point light is the small sphere
// around its position, a spot light the same sphere under the cone it emits into, and the sun a
// direction. The sphere is what gives a fixture a solid angle for the sampling to work with - a bare
// position would be a delta the resampling cannot weigh.

#ifndef RAB_LIGHT_INFO_HLSLI
#define RAB_LIGHT_INFO_HLSLI

#include "RAB_LightSample.hlsli"
#include "RAB_Surface.hlsli"

// The sun's sample sits this far away, which makes the shadow ray it feeds parallel to the direction
// the light arrives from.
#define RAB_DISTANT_LIGHT_DISTANCE 1e7f

RAB_LightInfo RAB_EmptyLightInfo()
{
  return (RAB_LightInfo)0;
}

// There is no compact light representation in this integration: the light buffer holds the frame's
// lights in their full form, and a sample stores the light's index into it. Loading a compact light
// therefore cannot happen, and storing one is declined (the SDK treats a refusal as "this light stays
// in the light buffer", which is always correct, only slower).
RAB_LightInfo RAB_LoadCompactLightInfo(uint linearIndex)
{
  return RAB_EmptyLightInfo();
}

bool RAB_StoreCompactLightInfo(uint linearIndex, RAB_LightInfo lightInfo)
{
  return false;
}

// The weight of a light for a volume of space, used by the SDK to build light grids (the ReGIR path
// and the light presampling). This integration builds neither.
float RAB_GetLightTargetPdfForVolume(RAB_LightInfo light, float3 volumeCenter, float volumeRadius)
{
  return 0.0f;
}

float3 rabSphericalDirection(float sinTheta, float cosTheta, float sinPhi, float cosPhi, float3 xAxis, float3 yAxis, float3 zAxis)
{
  return sinTheta * cosPhi * xAxis + sinTheta * sinPhi * yAxis + cosTheta * zAxis;
}

// The profile of a spot light: the host stages the cone as the cosines of its inner and outer angle
// (GpuRtLightInfo.coneAngles), and the surface has to fall inside the wider one, fading to the
// narrower one - the same falloff the engine's own shading applies to a spot light.
float rabSpotProfile(RAB_LightInfo lightInfo, float3 surfacePosition, float3 lightSamplePosition)
{
  const float3 lightAxis = normalize(lightInfo.directionAndType.xyz);
  const float3 toSurface = normalize(surfacePosition - lightSamplePosition);
  const float cosine = dot(lightAxis, toSurface);

  return smoothstep(min(lightInfo.coneAngles.y, lightInfo.coneAngles.x), max(lightInfo.coneAngles.y, lightInfo.coneAngles.x), cosine);
}

// Samples a light of the light buffer relative to a surface. The sample depends on nothing but the
// light and the two random numbers: the SDK stores exactly those in a reservoir and rebuilds the
// sample from them on any surface it is later resampled onto.
RAB_LightSample RAB_SamplePolymorphicLight(RAB_LightInfo lightInfo, RAB_Surface surface, float2 uv)
{
  RAB_LightSample lightSample = RAB_EmptyLightSample();
  lightSample.radiance = lightInfo.colorAndPower.rgb;

  const uint lightType = uint(lightInfo.directionAndType.w);

  if (lightType == RTXDI_LIGHT_TYPE_DIRECTIONAL)
  {
    // The sun: a single direction, so a single sample with the pdf of one direction, placed far
    // enough away that nothing the surface can see is beyond it.
    const float3 toLight = -normalize(lightInfo.directionAndType.xyz);
    lightSample.position = RAB_GetSurfaceWorldPos(surface) + toLight * RAB_DISTANT_LIGHT_DISTANCE;
    lightSample.normal = -toLight;
    lightSample.solidAnglePdf = 1.0f;
    lightSample.range = 0.0f;
    lightSample.visibilityClip = 0.0f;
    return lightSample;
  }

  const float3 lightPosition = lightInfo.positionAndRadius.xyz;
  const float lightRadius = lightInfo.positionAndRadius.w;
  const float3 toLight = lightPosition - RAB_GetSurfaceWorldPos(surface);
  const float lightDistance = length(toLight);

  if (lightRadius <= 0.0f || lightDistance <= lightRadius)
  {
    // A light without extent, or a surface so close to one that it stands inside its sphere: a point
    // sample of the light's centre, with the pdf of a single direction.
    lightSample.position = lightPosition;
    lightSample.normal = -toLight / max(lightDistance, 1e-6f);
    lightSample.solidAnglePdf = 1.0f;
    lightSample.range = lightInfo.coneAngles.z;
    lightSample.visibilityClip = RTXDI_LOCAL_LIGHT_VISIBILITY_CLIP;
  }
  else
  {
    // A sphere seen from outside is a cone: sample a direction inside it and take the point of the
    // sphere that direction leaves through, which puts the sample where the light actually emits from
    // and spreads the samples over the part of the sphere the surface can see.
    const float distanceSquared = lightDistance * lightDistance;
    const float radiusSquared = lightRadius * lightRadius;
    const float sinThetaMaxSquared = radiusSquared / distanceSquared;
    const float cosThetaMax = sqrt(max(0.0f, 1.0f - sinThetaMaxSquared));
    const float cosTheta = lerp(cosThetaMax, 1.0f, uv.y);
    const float sinThetaSquared = max(0.0f, 1.0f - cosTheta * cosTheta);

    const float distanceToSurface = lightDistance * cosTheta - sqrt(max(radiusSquared - distanceSquared * sinThetaSquared, 0.0f));
    const float cosAlpha = (distanceSquared + radiusSquared - distanceToSurface * distanceToSurface) / max(2.0f * lightDistance * lightRadius, 1e-6f);
    const float sinAlpha = sqrt(max(0.0f, 1.0f - cosAlpha * cosAlpha));

    const float3 coneAxis = toLight / lightDistance;
    const float3x3 coneFrame = ml::Geometry::GetBasis(coneAxis);

    float sinPhi;
    float cosPhi;
    sincos(2.0f * RTXDI_PI * uv.x, sinPhi, cosPhi);

    // The negated frame turns the sample around: it has to leave the sphere towards the surface, not
    // away from it.
    const float3 radiusVector =
        rabSphericalDirection(sinAlpha, cosAlpha, sinPhi, cosPhi, -coneFrame[0], -coneFrame[1], -coneFrame[2]);

    lightSample.position = lightPosition + radiusVector * lightRadius;
    lightSample.normal = radiusVector;
    lightSample.solidAnglePdf = 1.0f / (2.0f * RTXDI_PI * (1.0f - cosThetaMax));
    lightSample.range = lightInfo.coneAngles.z;
    lightSample.visibilityClip = RTXDI_LOCAL_LIGHT_VISIBILITY_CLIP;
  }

  if (lightType == RTXDI_LIGHT_TYPE_SPOT)
    lightSample.radiance *= rabSpotProfile(lightInfo, RAB_GetSurfaceWorldPos(surface), lightSample.position);

  return lightSample;
}

#endif // RAB_LIGHT_INFO_HLSLI
