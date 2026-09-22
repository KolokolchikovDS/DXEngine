// RAB_LightSampling.hlsli — the weights and the shading the resampling works from.
//
// The SDK never shades a light sample itself: it asks the bridge how much a sample would contribute to
// a surface (that ratio is the target pdf the RIS stream is built on) and leaves the final shading to
// the application, so this is where the engine's BRDF meets the SDK's light samples.

#ifndef RAB_LIGHT_SAMPLING_HLSLI
#define RAB_LIGHT_SAMPLING_HLSLI

#include "RAB_LightInfo.hlsli"
#include "RAB_LightSample.hlsli"
#include "RAB_Material.hlsli"
#include "RAB_Surface.hlsli"

// The sky is not in the light buffer: its contribution stays with the image based lighting the
// engine's own shading applies, and counting it here as well would add it twice. So no sample of the
// environment map exists, and its probability of being sampled is zero.
float2 RAB_GetEnvironmentMapRandXYFromDir(float3 worldDirection)
{
  return float2(0.0f, 0.0f);
}

float RAB_EvaluateEnvironmentMapSamplingPdf(float3 lightDirection)
{
  return 0.0f;
}

// The local lights are selected uniformly out of their region of the light buffer, so a light's own
// probability is one over the number of lights in it.
float RAB_EvaluateLocalLightSourcePdf(uint lightIndex)
{
  return 1.0f / max(g_rtxdiConstants.lightBufferParams.localLightBufferRegion.numLights, 1u);
}

void RAB_GetLightDirDistance(RAB_Surface surface, RAB_LightSample lightSample, out float3 o_lightDirection, out float o_lightDistance)
{
  const float3 toLight = lightSample.position - RAB_GetSurfaceWorldPos(surface);
  o_lightDistance = length(toLight);
  o_lightDirection = toLight / max(o_lightDistance, 1e-6f);
}

float3 RAB_GetReflectedRadianceForSurface(float3 incomingRadianceLocation, float3 incomingRadiance, RAB_Surface surface)
{
  const float3 lightDirection = normalize(incomingRadianceLocation - RAB_GetSurfaceWorldPos(surface));
  return incomingRadiance * RAB_SurfaceEvaluateBrdfTimesNoL(surface, lightDirection);
}

// The smooth windowing to zero at the light's range, mirroring the raster punctual falloff: exact
// below 70% of the range, C1-smooth fade over the last 30%. Applied to the shading and to the
// resampling target alike, so the weights stay consistent with what they weigh.
float rabRangeFade(RAB_LightSample lightSample, RAB_Surface surface)
{
  if (lightSample.range <= 0.0f)
    return 1.0f;
  const float distance = length(lightSample.position - RAB_GetSurfaceWorldPos(surface));
  return 1.0f - smoothstep(0.7f, 1.0f, distance / lightSample.range);
}

// Direct lighting of one surface from one light sample: the BRDF's response to the radiance arriving
// from the sample, divided by the pdf the sample was drawn with. The caller scales it by the
// reservoir's inverse pdf, which is what turns the sample into an estimate of the direct lighting.
float3 RAB_ShadeSurfaceWithLightSample(RAB_LightSample lightSample, RAB_Surface surface)
{
  if (lightSample.solidAnglePdf <= 0.0f)
    return float3(0.0f, 0.0f, 0.0f);

  const float3 lightDirection = normalize(lightSample.position - RAB_GetSurfaceWorldPos(surface));
  return lightSample.radiance * rabRangeFade(lightSample, surface) * RAB_SurfaceEvaluateBrdfTimesNoL(surface, lightDirection) / lightSample.solidAnglePdf;
}

// The target pdf of the resampling: what this light sample would contribute to this surface. It is
// proportional to the reflected radiance and deliberately blind to visibility - the approximation the
// SDK documents as the second best one, because tracing a ray per candidate light would cost more than
// the noise it removes.
float RAB_GetLightSampleTargetPdfForSurface(RAB_LightSample lightSample, RAB_Surface surface)
{
  if (lightSample.solidAnglePdf <= 0.0f)
    return 0.0f;

  const float3 reflectedRadiance = RAB_GetReflectedRadianceForSurface(lightSample.position, lightSample.radiance, surface);
  return RTXDI_Luminance(reflectedRadiance) * rabRangeFade(lightSample, surface) / lightSample.solidAnglePdf;
}

// The engine's lights are analytic: they are not geometry in the scene's top level structure, so a
// BRDF ray can never end on one (an emissive surface would have to be a light first, and there are
// none). Reporting "the ray found something that is not a light" is what keeps the SDK from falling
// back to environment map sampling, which this integration does not do.
bool RAB_TraceRayForLocalLight(float3 origin, float3 direction, float tMin, float tMax, out uint o_lightIndex, out float2 o_randXY)
{
  o_lightIndex = RTXDI_InvalidLightIndex;
  o_randXY = float2(0.0f, 0.0f);
  return true;
}

#endif // RAB_LIGHT_SAMPLING_HLSLI
