#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// The fog pass only samples tables, so it does not need the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture3D<float4> g_atmosphereAerialPerspective : register(t0);
Texture2D<float> g_sceneDepth : register(t1);
SamplerState g_linearClampSampler : register(s0);
SamplerState g_pointClampSampler : register(s1);

struct FogOutput
{
  float4 position : SV_POSITION;
  float2 uv : TEXCOORD0;
};

FogOutput VS(uint vertexId : SV_VertexID)
{
  const float2 uv   = float2((vertexId << 1) & 2, vertexId & 2);
  const float2 clip = uv * 2.0f - 1.0f;

  FogOutput output;
  output.position = float4(clip, 0.0f, 1.0f);
  // Screen space uv (y down) for the depth and froxel lookups and farPlanePosition: the clip-mapped
  // uv grows upwards, passing it straight mirrors the ray and flips the volume/depth reads.
  output.uv       = float2(uv.x, 1.0f - uv.y);
  return output;
}

// Applies the aerial perspective to the lit scene: the froxel grid holds the in-scattered light
// and the transmittance along each view ray, so the blend the pass is set up with turns into the
// physical composite, scene * transmittance + in-scattered light.
float4 PS(FogOutput input) : SV_TARGET
{
  if (g_frameData.renderMode != RENDER_MODE_LIT)
    discard;

  // The sky carries the whole atmosphere already (the sky table is the integral all the way to
  // space); only geometry gets the froxel pass.
  const float depth = g_sceneDepth.SampleLevel(g_pointClampSampler, input.uv, 0.0f);
  if (depth >= 1.0f)
    return float4(0.0f, 0.0f, 0.0f, 1.0f);

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, input.uv) - cameraPosition);

  // The froxel grid is indexed by the screen position and the distance along the ray, so the
  // view space depth of the pixel has to be stretched back out to that distance.
  const float3 viewForward = normalize((farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition));
  const float viewDepth    = viewDepthFromBuffer(depth, CAMERA_Z_NEAR, CAMERA_Z_FAR);
  const float distanceKm   = viewDepth / max(dot(rayDirection, viewForward), 1e-3f) * ATMOSPHERE_WORLD_TO_KM;

  const float sliceUv = aerialPerspectiveDistanceToSliceUv(distanceKm);
  const float4 froxel = g_atmosphereAerialPerspective.SampleLevel(g_linearClampSampler, float3(input.uv, sliceUv), 0.0f);

  // Within the first slice the contribution fades in: at zero distance the atmosphere must be an
  // identity, not a step.
  const float weight        = saturate(distanceKm * (ATMOSPHERE_AERIAL_PERSPECTIVE_SIZE / ATMOSPHERE_AERIAL_PERSPECTIVE_DISTANCE_KM) * 2.0f);
  const float transmittance = lerp(1.0f, froxel.a, weight);
  const float illuminance   = SUN_INTENSITY * ATMOSPHERE_SKY_INTENSITY;

  return float4(froxel.rgb * weight * illuminance, transmittance);
}
