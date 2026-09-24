// Ray traced specular reflections: one ray per half resolution pixel, from the surface the geometry
// pass stored into the G-buffer, and the reflected radiance is what the deferred shading's specular
// term takes where this pass has a sample (see tracedSpecularAmbient in DeferredShading.hlsl). The
// prefiltered environment cube keeps the part of a rough lobe a single ray cannot know, and stands in
// wherever the pass wrote nothing.
//
// Half resolution because a reflection is a low frequency signal next to the surfaces it reflects; the
// shading samples it bilinearly. The alpha of a texel says whether it holds a real sample this frame.
//
// The material read is deliberately small: the pass needs the surface's roughness (to pick the cube's
// mip on a miss and to let the shading's own weight do the culling) and, for a hit, its base colour.
// Everything the *shading* weighs the result with - F0, the split sum, the layer attenuation - comes
// from its own PbrMaterial, so this pass never has to mirror the material evaluation.
#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

#include "Include/Utils.hlsli"

// The camera helpers (the far plane position of a screen ray) come with the atmosphere header, exactly
// as the deferred shading takes them.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>
#include "Include/Octahedral.hlsli"
#include "Include/Clouds.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D<float4> g_gBufferUV : register(t0);
Texture2D<float4> g_gBufferNormalTangent : register(t1);
Texture2D<uint> g_gBufferMaterial : register(t2);
Texture2D<float> g_sceneDepth : register(t3);
StructuredBuffer<GpuMaterialData> g_materials : register(t4);
RaytracingAccelerationStructure g_sceneTlas : register(t5);
StructuredBuffer<GpuRtInstanceData> g_rtInstances : register(t6);
ByteAddressBuffer g_rtVertices : register(t7);
ByteAddressBuffer g_rtIndices : register(t8);
TextureCube<float4> g_environmentRadiance : register(t9);
Texture2D<float> g_cloudShadowMap : register(t10);
// The transmittance table the sun disk helper reads, the one the sky bake hands it.
Texture2D<float4> g_atmosphereTransmittance : register(t11);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

Texture2D g_textures[] : register(t0, space1);

RWTexture2D<float4> g_reflection : register(u0);

#include "Include/MaterialSampling.hlsli"

// The environment cube's mip for a roughness, the same mapping Pbr.hlsli's sampleEnvironmentSpecular
// uses: the chain carries one mip per roughness level.
float3 sampleEnvironmentRough(TextureCube<float4> radiance, SamplerState linearClamp, float3 direction, float linearRoughness)
{
  const float mip = saturate(linearRoughness) * float(ENVIRONMENT_CUBE_MIPS - 1);
  return radiance.SampleLevel(linearClamp, direction, mip).rgb;
}

// The base colour a hit surface reflects with: its own albedo, the same rule the probe trace's shade
// uses. A hit that is not a surface we can shade (a backface) contributes nothing.
float3 hitAlbedo(const GpuMaterialData material, const GpuRtInstanceData instanceData, uint primitiveId, out float3 normalW)
{
  const uint indexBase = instanceData.indexOffsetBytes + primitiveId * 12;
  const uint index0    = g_rtIndices.Load(indexBase + 0);
  const uint index1    = g_rtIndices.Load(indexBase + 4);
  const uint index2    = g_rtIndices.Load(indexBase + 8);

  const uint stride   = sizeof(float) * RT_VERTEX_STRIDE_FLOATS;
  const uint uvOffset = sizeof(float) * 3;

  const float3 vertex0 = float3(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride),
                                g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + 4),
                                g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + 8));
  const float3 vertex1 = float3(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride),
                                g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride + 4),
                                g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride + 8));
  const float3 vertex2 = float3(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride),
                                g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride + 4),
                                g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride + 8));

  normalW = normalize(cross(vertex1 - vertex0, vertex2 - vertex0));

  const float2 uv0 = float2(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset),
                            g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset + 4));

  float3 albedo = material.baseColorFactor.rgb;
  if (material.flags & MATERIAL_FLAG_HAS_BASE_COLOR)
    albedo *= sampleMaterialTexture(material.baseColorTextureIndex, resolveMaterialUv(uv0, uv0, material.baseColorTransform), material.flags).rgb;

  // An emissive surface reflects its own glow - the lit lamp glass a street's puddles show.
  float3 emissive = material.emissiveFactor.rgb * material.emissiveStrength;
  if (material.flags & MATERIAL_FLAG_HAS_EMISSIVE)
    emissive *= sampleMaterialTexture(material.emissiveTextureIndex, resolveMaterialUv(uv0, uv0, material.emissiveTransform), material.flags).rgb;

  return emissive + albedo * 0.31830989f; // 1/PI: the Lambert the surface reflects the frame's light with
}

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  // One thread per two by two block of the render target: the block's top left texel stands for it.
  const uint2  halfPixel = dispatchThreadId.xy;
  const uint2  pixel     = halfPixel * 2u;

  uint2 size;
  g_reflection.GetDimensions(size.x, size.y);
  if (halfPixel.x >= size.x || halfPixel.y >= size.y)
    return;

  const float2 uv = (float2(pixel) + 0.5f) / (float2(size) * 2.0f);

  const float depth = g_sceneDepth.Load(int3(pixel, 0));
  if (depth >= 1.0f)
  {
    g_reflection[halfPixel] = float4(0.0f, 0.0f, 0.0f, 0.0f);
    return;
  }

  // The world position the deferred shading reconstructs, with the same helpers and conventions: the
  // projection maps a view depth to depth = A * (1 - near / viewDepth).
  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
  const float3 viewForward    = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);
  const float  projectionA    = g_frameData.renderCamera.proj[2][2];
  const float  nearPlane      = -g_frameData.renderCamera.proj[3][2] / projectionA;
  const float  viewDepth      = nearPlane / max(1.0f - depth / projectionA, 1.0e-6f);
  const float3 positionW      = cameraPosition + rayDirection * (viewDepth / max(dot(rayDirection, viewForward), 1.0e-3f));

  const float4 uvAndUv1        = g_gBufferUV.Load(int3(pixel, 0));
  const float4 normalAndTangent = g_gBufferNormalTangent.Load(int3(pixel, 0));
  const uint   materialAndFlags = g_gBufferMaterial.Load(int3(pixel, 0));

  const float3 normalW = decodeOctahedral(normalAndTangent.xy);
  const GpuMaterialData material = g_materials[materialAndFlags & 0xFFFFu];

  // The roughness the cube's mip and the shading's weight are picked by, from the material's own map
  // (first UV set: the ray tracing geometry carries one).
  float roughness = material.metallicRoughnessFactor.y;
  if (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS)
    roughness *= sampleMaterialTexture(material.metallicRoughnessTextureIndex,
                                       resolveMaterialUv(uvAndUv1.xy, uvAndUv1.zw, material.metallicRoughnessTransform),
                                       material.flags)
                     .g;
  const float linearRoughness = roughness * roughness;

  // Already too rough for a single ray to say anything: the cube owns the lobe.
  if (linearRoughness > RT_REFLECTION_ROUGHNESS_MAX)
  {
    g_reflection[halfPixel] = float4(0.0f, 0.0f, 0.0f, 0.0f);
    return;
  }

  const float3 viewDir    = normalize(cameraPosition - positionW);
  const float3 reflectDir = reflect(-viewDir, normalW);

  RayDesc ray;
  ray.Origin    = positionW + normalW * RT_REFLECTION_NORMAL_BIAS;
  ray.Direction = reflectDir;
  ray.TMin      = 0.0f;
  ray.TMax      = RT_REFLECTION_MAX_DISTANCE;

  RayQuery<RAY_FLAG_NONE> query;
  query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, 0xFF, ray);
  while (query.Proceed())
  {
  }

  if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
  {
    // Nothing in the way: the sky along the reflected direction, at the mip the roughness asks for.
    const float  roughMip = saturate(linearRoughness) * float(ENVIRONMENT_CUBE_MIPS - 1);
    const float3 sky      = max(sampleEnvironmentRough(g_environmentRadiance, g_linearClampSampler, reflectDir, linearRoughness), 0.0f);

    // ...and the sun's own disk, which no level of the cube carries at a resolution a half resolution
    // ray can sample: the bake keeps the disk out of every level the prefilter reads (it would bake
    // fireflies into each rough mip) and composites it only into the sharp mirror level, where it is
    // one texel wide. So the pass adds it itself, with the same helper and the same terms the bake
    // does - a cloud in front of the sun takes it away, exactly as it does for the sky - and lets it
    // go as the surface roughens past the sharp level, where the punctual sun of the shading is what
    // gives the surface its highlight instead.
    const float sunDiskWeight = saturate(1.0f - roughMip);
    float3 sunDisk = 0.0f;
    if (sunDiskWeight > 0.0f)
    {
      const float cloudTransmittance = cloudLayerShadow(cameraPosition,
                                                        g_cloudShadowMap,
                                                        g_linearClampSampler,
                                                        float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ),
                                                        g_frameData.cloudShadowExtent,
                                                        g_frameData.cloudShadowsEnabled != 0);
      sunDisk = cloudTransmittance * sunDiskWeight
          * sunDiskLuminance(atmosphereParameters(),
                             worldToPlanetPosition(cameraPosition),
                             reflectDir,
                             sunDirectionFromFrame(g_frameData),
                             SUN_INTENSITY * ATMOSPHERE_SKY_INTENSITY,
                             g_atmosphereTransmittance,
                             g_linearClampSampler);
    }

    g_reflection[halfPixel] = float4((sky + sunDisk) * ENVIRONMENT_SPECULAR_INTENSITY, 1.0f);
    return;
  }

  const GpuRtInstanceData instanceData = g_rtInstances[query.CommittedInstanceID()];
  const GpuMaterialData   hitMaterial  = g_materials[instanceData.materialIndex];

  float3 hitNormalW = float3(0.0f, 1.0f, 0.0f);
  float3 albedo     = hitAlbedo(hitMaterial, instanceData, query.CommittedPrimitiveIndex(), hitNormalW);

  // What the hit reflects: the frame's light on its own normal - the sun through the cloud layer, as the
  // probe trace shades it - plus the sky it sees. No shadow ray and no local lights: a reflection is a
  // cheap second look, not a second bounce.
  const float3 hitPosition   = ray.Origin + reflectDir * query.CommittedRayT();
  const float3 hitShadingN   = dot(hitNormalW, reflectDir) > 0.0f ? -hitNormalW : hitNormalW;
  const float3 sunDirection  = normalize(-g_frameData.sun.directionAndIntensity.xyz);
  const float  cloudShadow   = cloudLayerShadow(hitPosition,
                                               g_cloudShadowMap,
                                               g_linearClampSampler,
                                               float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ),
                                               g_frameData.cloudShadowExtent,
                                               g_frameData.cloudShadowsEnabled != 0);
  const float3 sunIrradiance = g_frameData.sun.colorAndPadding.xyz * g_frameData.sun.directionAndIntensity.w
      * saturate(dot(hitShadingN, sunDirection)) * cloudShadow;
  const float3 skyIrradiance = g_environmentRadiance.SampleLevel(g_linearClampSampler, hitShadingN, ENVIRONMENT_CUBE_MIPS - 1).rgb;

  // albedo already carries the 1/PI.
  const float3 radiance = albedo * (sunIrradiance + skyIrradiance);
  g_reflection[halfPixel] = float4(max(radiance, 0.0f) * ENVIRONMENT_SPECULAR_INTENSITY, 1.0f);
}
