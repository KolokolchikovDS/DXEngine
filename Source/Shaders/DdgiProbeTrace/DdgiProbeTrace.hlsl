// The DDGI probe trace: one thread per probe ray. The SDK lays the rays of a probe out on the sphere
// and packs them into the probe ray data texture; this shader walks them with an inline ray query (no
// shader binding table anywhere in this engine) and writes what each ray found: the sky in the ray
// direction on a miss, the surface's own reflection of the sun and the sky on a hit.
//
// The SDK headers want their switches before they are included, and they have to live here rather than
// on the compiler command line: ShaderMake hashes a --define into the output name, and CShaderFactory
// looks for the plain <name>_<entry>.dxil. HLSL is what sends them down the shader side of their
// host/shaders split - without it DDGIRootConstants.h reaches for the C++ Types.h, which no shader
// compiler can read.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#define CONSTS_REGISTER b2
#define CONSTS_SPACE space0
#include <ddgi/include/ProbeCommon.hlsl>
#include <ddgi/include/DDGIRootConstants.hlsl>

#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include "Include/Utils.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

RaytracingAccelerationStructure g_sceneTlas : register(t0);
StructuredBuffer<DDGIVolumeDescGPU> g_ddgiVolumes : register(t1);
StructuredBuffer<GpuMaterialData> g_materials : register(t2);
StructuredBuffer<GpuRtInstanceData> g_rtInstances : register(t3);
ByteAddressBuffer g_rtVertices : register(t4);
ByteAddressBuffer g_rtIndices : register(t5);
TextureCube<float4> g_environmentRadiance : register(t6);
TextureCube<float4> g_environmentIrradiance : register(t7);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

Texture2D g_textures[] : register(t0, space1);

RWTexture2DArray<float4> g_probeRayData : register(u0);

#include "Include/MaterialSampling.hlsli"

// A probe that sits on a surface must not hit it, and a probe ray is not meant to travel further than
// the scene: both are the SDK sample's own numbers.
#define DDGI_PROBE_ORIGIN_OFFSET 0.1f
#define DDGI_RAY_T_MAX 1000.0f

// One texel per ray: the rays run along x, the probes of a plane along y, the planes along z.
uint3 probeRayCoordinate(DDGIVolumeDescGPU volume, int3 probeCoords, uint rayIndex)
{
  const uint raysPerPlane = uint(volume.probeCounts.x * volume.probeCounts.y);
  const uint probeIndex   = uint(DDGIGetProbeIndex(probeCoords, volume));
  return uint3(rayIndex, probeIndex % raysPerPlane, probeIndex / raysPerPlane);
}

// What a ray that stopped on a surface carries back: the surface reflects the light that reaches it,
// which for a first bounce is the sun and the sky.
float3 shadeProbeHit(RayQuery<RAY_FLAG_NONE> query, float3 directionW, out float hitDistance)
{
  const uint   instanceId  = query.CommittedInstanceID();
  const uint   primitiveId = query.CommittedPrimitiveIndex();
  hitDistance              = query.CommittedRayT();

  const GpuRtInstanceData instanceData = g_rtInstances[instanceId];
  const GpuMaterialData   material     = g_materials[instanceData.materialIndex];

  // The triangle's world space normal, out of the same buffers the shadow pass reads.
  const uint indexBase = instanceData.indexOffsetBytes + primitiveId * 12;
  const uint index0    = g_rtIndices.Load(indexBase + 0);
  const uint index1    = g_rtIndices.Load(indexBase + 4);
  const uint index2    = g_rtIndices.Load(indexBase + 8);

  const uint stride   = sizeof(float) * RT_VERTEX_STRIDE_FLOATS;
  const uint uvOffset = sizeof(float) * 3;

  const float3 vertex0 = float3(
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + 4),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + 8));
  const float3 vertex1 = float3(
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride + 4),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride + 8));
  const float3 vertex2 = float3(
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride + 4),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride + 8));

  float3 normalW = normalize(cross(vertex1 - vertex0, vertex2 - vertex0));
  if (dot(normalW, directionW) > 0.0f)
    normalW = -normalW;

  const float2 uv0 = float2(
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset),
      g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset + 4));

  float3 albedo = material.baseColorFactor.rgb;
  if (material.flags & MATERIAL_FLAG_HAS_BASE_COLOR)
    albedo *= sampleMaterialTexture(material.baseColorTextureIndex, resolveMaterialUv(uv0, uv0, material.baseColorTransform), material.flags).rgb;

  const float3 sunDirection  = normalize(-g_frameData.sun.directionAndIntensity.xyz);
  const float3 sunIrradiance = g_frameData.sun.directionAndIntensity.rgb * saturate(dot(normalW, sunDirection));
  const float3 skyIrradiance = g_environmentIrradiance.SampleLevel(g_linearClampSampler, normalW, 0.0f).rgb * ENVIRONMENT_DIFFUSE_INTENSITY;

  // Lambert: the ray carries the radiance the surface sends back along its own direction.
  return albedo * (sunIrradiance + skyIrradiance) / 3.14159265f;
}

[numthreads(64, 1, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const DDGIVolumeDescGPU volume = g_ddgiVolumes[GetDDGIVolumeConstantsIndex()];
  const uint probeRays           = uint(volume.probeCounts.x * volume.probeCounts.y * volume.probeCounts.z) * uint(volume.probeNumRays);
  if (dispatchThreadId.x >= probeRays)
    return;

  const uint probeIndex = dispatchThreadId.x / uint(volume.probeNumRays);
  const uint rayIndex   = dispatchThreadId.x % uint(volume.probeNumRays);

  const int3   probeCoords   = DDGIGetProbeCoords(int(probeIndex), volume);
  const float3 probePosition = DDGIGetProbeWorldPosition(probeCoords, volume);
  const float3 directionW    = DDGIGetProbeRayDirection(int(rayIndex), volume);
  const uint3  coordinate    = probeRayCoordinate(volume, probeCoords, rayIndex);

  RayDesc ray;
  ray.Origin    = probePosition + directionW * DDGI_PROBE_ORIGIN_OFFSET;
  ray.Direction = directionW;
  ray.TMin      = 0.0f;
  ray.TMax      = DDGI_RAY_T_MAX;

  RayQuery<RAY_FLAG_NONE> query;
  query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, 0xFF, ray);
  while (query.Proceed())
  {
  }

  if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
  {
    const float3 sky = g_environmentRadiance.SampleLevel(g_linearClampSampler, directionW, 0.0f).rgb;
    DDGIStoreProbeRayMiss(g_probeRayData, coordinate, volume, sky);
    return;
  }

  float hitDistance = 0.0f;
  const float3 radiance = shadeProbeHit(query, directionW, hitDistance);
  DDGIStoreProbeRayFrontfaceHit(g_probeRayData, coordinate, volume, radiance, hitDistance);
}
