// RAB_LightSample.hlsli — one sample of one light, as the resampling passes it around.
//
// The sample is what the resampling stores, and it is derived from the light alone: the SDK keeps the
// light index and the two random numbers that produced the sample in the reservoir, and rebuilds the
// sample from those whenever it needs to weigh it against some other surface. That is why a light of
// the engine's light buffer has to be sampleable from (light, uv) without any other state.

#ifndef RAB_LIGHT_SAMPLE_HLSLI
#define RAB_LIGHT_SAMPLE_HLSLI

struct RAB_LightSample
{
  float3 position;
  float3 normal;
  float3 radiance;
  float solidAnglePdf;
  // Range of the light for the smooth windowing (0 = infinite, like the sun): the resampling
  // weights and the shading fade the sample exactly the way the raster punctual falloff does,
  // so the two paths agree at the edge of the range instead of one of them cutting hard.
  float range;
  // Distance from the sample towards the surface that the visibility stays out of: the light's own
  // fixture lives there (see RTXDI_LOCAL_LIGHT_VISIBILITY_CLIP). Zero for a light that has none.
  float visibilityClip;
};

RAB_LightSample RAB_EmptyLightSample()
{
  return (RAB_LightSample)0;
}

float3 RAB_LightSamplePosition(RAB_LightSample lightSample)
{
  return lightSample.position;
}

float3 RAB_LightSampleRadiance(RAB_LightSample lightSample)
{
  return lightSample.radiance;
}

float RAB_LightSampleSolidAnglePdf(RAB_LightSample lightSample)
{
  return lightSample.solidAnglePdf;
}

// Every light this integration publishes is analytic: a sphere around a fixture, the cone it emits
// into, or the direction the sun arrives from. None of them is geometry in the scene, so the SDK may
// skip the MIS between light sampling and BRDF sampling - which is correct here, because a BRDF ray
// cannot end on a light that is not in the scene (see RAB_TraceRayForLocalLight).
bool RAB_IsAnalyticLightSample(RAB_LightSample lightSample)
{
  return true;
}

#endif // RAB_LIGHT_SAMPLE_HLSLI
