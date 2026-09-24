// The DDGI probe trace: one thread per probe ray. The SDK lays the rays of a probe out on the sphere
// and packs them into the probe ray data texture; this shader walks them with an inline ray query (no
// shader binding table anywhere in this engine) and writes what each ray found: the sky in the ray
// direction on a miss, the surface's own reflection of the frame's light on a hit.
//
// A probe ray has to agree with the rest of the frame about three things, or the indirect light tells a
// different story than the direct one:
//   * which light the scene is lit by. By day that is the sun, through the same cloud layer shadow the
//     direct lighting takes; by night it is the local fixtures, with the falloff, range window and cone
//     the shading gives them (see calcDirectLighting in Pbr.hlsli). The sky cube is the same bake in
//     both, so at night it carries the night factor the shared ambient carries.
//   * what stops light. Alpha masked cards (foliage, grilles) are clipped by the raster path and
//     stepped past by the traced shadows; a probe ray that stopped on a leaf would carry the leaf's own
//     light into the whole probe. The ray steps past up to DDGI_PROBE_MAX_ALPHA_HITS of them and shades
//     what is behind - and treats a stack deeper than that as solid, so no sky leaks through a bush.
//   * which side of a surface it hit. A hit from behind is a backface, and the SDK stores it as one (a
//     negative distance, no radiance): the blending drops backface samples, relocation moves a probe
//     whose fixed rays mostly hit backfaces out of the geometry it sits in, and classification marks
//     such a probe inactive. A probe inside a wall therefore stops lighting the street through it.
//
// The switches have to be in this file rather than on the command line: ShaderMake hashes a --define
// into the output name, and CShaderFactory looks for the plain <name>_<entry>.dxil. HLSL is what sends
// them down the shader side of their host/shaders split - without it DDGIRootConstants.h reaches for
// the C++ Types.h, which no shader compiler can read. The root constants sit at b1: the frame data is
// the pass's first constant buffer.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#define CONSTS_REGISTER b1
#define CONSTS_SPACE space0

#include "Include/DdgiShaderConfig.hlsli"

#include <ddgi/include/ProbeCommon.hlsl>
#include <ddgi/include/DDGIRootConstants.hlsl>

#include "Include/Utils.hlsli"
#include "Include/Clouds.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

RaytracingAccelerationStructure g_sceneTlas : register(t0);
StructuredBuffer<DDGIVolumeDescGPUPacked> g_ddgiVolumes : register(t1);
StructuredBuffer<GpuMaterialData> g_materials : register(t2);
StructuredBuffer<GpuRtInstanceData> g_rtInstances : register(t3);
ByteAddressBuffer g_rtVertices : register(t4);
ByteAddressBuffer g_rtIndices : register(t5);
TextureCube<float4> g_environmentRadiance : register(t6);
TextureCube<float4> g_environmentIrradiance : register(t7);
// The probe data: the offsets relocation moved the probes by. A probe's world position is its grid
// position plus this offset, and the rays of the probe have to start from where the probe actually is -
// otherwise the volume would trace and shade two different sets of probes.
Texture2DArray<float4> g_ddgiProbeData : register(t8);
// The cloud layer's shadow over the sun, the same map the direct lighting reads (see Clouds.hlsli).
Texture2D<float> g_cloudShadowMap : register(t9);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

Texture2D g_textures[] : register(t0, space1);

RWTexture2DArray<float4> g_probeRayData : register(u0);

#include "Include/MaterialSampling.hlsli"

// The irradiance the frame's own lighting leaves on a surface with the given normal at the given point:
// the sun through the cloud layer by day, the local fixtures by night. The rule is calcDirectLighting's
// (Pbr.hlsli) and the constants are the shading's own, so a probe and the pixel next to it see one
// scene rather than two.
float3 sampleFrameIrradiance(float3 shadingNormal, float3 positionW)
{
  const bool night = (g_frameData.renderMode == RENDER_MODE_NIGHT);

  if (!night)
  {
    const float3 sunDirection = normalize(-g_frameData.sun.directionAndIntensity.xyz);
    const float  cloudShadow  = cloudLayerShadow(positionW,
                                                g_cloudShadowMap,
                                                g_linearClampSampler,
                                                float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ),
                                                g_frameData.cloudShadowExtent,
                                                g_frameData.cloudShadowsEnabled != 0);
    // The sun's colour and intensity are what enters, not its direction: the direction vector is a unit
    // vector, and using it as a colour (as the first version of this term did) leaves the sun's light
    // out of the volume entirely.
    return g_frameData.sun.colorAndPadding.xyz * g_frameData.sun.directionAndIntensity.w * saturate(dot(shadingNormal, sunDirection)) * cloudShadow;
  }

  // The fixtures, with the shading's own falloff, range window and spot cone. A probe casts no shadow
  // rays of its own: what keeps light from crossing a wall is the distance atlas the shading biases its
  // lookups by, not a shadow term in here.
  float3 irradiance = float3(0.0f, 0.0f, 0.0f);
  for (uint lightIndex = 0; lightIndex < g_frameData.lightCount; ++lightIndex)
  {
    const LightData light = g_frameData.lights[lightIndex];

    const float3 toLight = light.positionAndRange.xyz - positionW;
    const float  dist    = length(toLight);
    if (light.positionAndRange.w > 0.0f && dist > light.positionAndRange.w)
      continue;

    const float3 lightDir = toLight / max(dist, 1.0e-4f);
    const float  cosLight = saturate(dot(shadingNormal, lightDir));
    if (cosLight <= 0.0f)
      continue;

    float atten = 1.0f / (1.0f + dist * dist);
    if (light.positionAndRange.w > 0.0f)
      atten *= 1.0f - smoothstep(0.7f, 1.0f, dist / light.positionAndRange.w);

    if (asuint(light.typeAndAngles.y) == LIGHT_TYPE_SPOT)
    {
      const float cosAng = dot(-lightDir, normalize(light.directionAndIntensity.xyz));
      const float inner  = cos(light.colorAndAngles.w);
      const float outer  = cos(light.typeAndAngles.x);
      atten *= saturate((cosAng - outer) / max(inner - outer, 1.0e-4f));
    }

    irradiance += light.colorAndAngles.rgb * light.directionAndIntensity.w * cosLight * atten;
  }

  return irradiance;
}

// What a ray that stopped on a surface carries back: the surface reflects the light that reaches it,
// which for a first bounce is the frame's own light plus the sky - and its own emission, which is what
// makes a lit lamp's glass reach the volume without a light buffer.
//
// The normal is reported unflipped, because the caller has to tell a hit from the front from a hit from
// behind, and the alpha is reported so that it can skip a card that does not stop light.
float3 shadeProbeHit(RayQuery<RAY_FLAG_NONE> query, float3 directionW, float3 positionWHit, const GpuRtInstanceData instanceData,
                     const GpuMaterialData material, out float3 normalW, out float alpha)
{
  const uint primitiveId = query.CommittedPrimitiveIndex();

  // The triangle's world space normal, out of the same buffers the shadow pass reads.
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
  const float3 shadingNormal = dot(normalW, directionW) > 0.0f ? -normalW : normalW;

  const float2 uv0 = float2(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset),
                            g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset + 4));

  float3 albedo = material.baseColorFactor.rgb;
  if (material.flags & MATERIAL_FLAG_HAS_BASE_COLOR)
    albedo *= sampleMaterialTexture(material.baseColorTextureIndex, resolveMaterialUv(uv0, uv0, material.baseColorTransform), material.flags).rgb;

  alpha = 1.0f;
  if (material.flags & MATERIAL_FLAG_ALPHA_MASK)
    alpha = sampleMaterialTexture(material.baseColorTextureIndex, resolveMaterialUv(uv0, uv0, material.baseColorTransform), material.flags).a;

  // The sky: one bake serves both modes, so at night it carries the same factor the shared ambient
  // applies to it (NIGHT_ENVIRONMENT_INTENSITY in Surface.hlsli) - or the volume would hold a day sky
  // in a night shot.
  float3 skyIrradiance = g_environmentIrradiance.SampleLevel(g_linearClampSampler, shadingNormal, 0.0f).rgb * ENVIRONMENT_DIFFUSE_INTENSITY;
  if (g_frameData.renderMode == RENDER_MODE_NIGHT)
    skyIrradiance *= NIGHT_ENVIRONMENT_INTENSITY;

  // glTF: a material without an emissive texture emits white, so the factor and the strength act on
  // their own (the flag only tells whether there is a texture to sample).
  float3 emissive = material.emissiveFactor.rgb * material.emissiveStrength;
  if (material.flags & MATERIAL_FLAG_HAS_EMISSIVE)
    emissive *= sampleMaterialTexture(material.emissiveTextureIndex, resolveMaterialUv(uv0, uv0, material.emissiveTransform), material.flags).rgb;

  // Lambert: the ray carries the radiance the surface sends back along its own direction. Emission is a
  // radiance already and is not scaled by the albedo.
  return emissive + albedo * (sampleFrameIrradiance(shadingNormal, positionWHit) + skyIrradiance) / 3.14159265f;
}

[numthreads(64, 1, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const DDGIVolumeDescGPU volume = UnpackDDGIVolumeDescGPU(g_ddgiVolumes[GetDDGIVolumeConstantsIndex()]);
  const uint probeRays           = uint(volume.probeCounts.x * volume.probeCounts.y * volume.probeCounts.z) * uint(volume.probeNumRays);
  if (dispatchThreadId.x >= probeRays)
    return;

  const uint probeIndex = dispatchThreadId.x / uint(volume.probeNumRays);
  const uint rayIndex   = dispatchThreadId.x % uint(volume.probeNumRays);

  const int3   probeCoords   = DDGIGetProbeCoords(int(probeIndex), volume);
  const float3 probePosition = DDGIGetProbeWorldPosition(probeCoords, volume, g_ddgiProbeData);
  const float3 directionW    = DDGIGetProbeRayDirection(int(rayIndex), volume);
  // The SDK's own ray data layout, the one the blending kernels read back: the rays run along x, the
  // probes of a plane along y, the planes along z. A hand rolled mapping here writes the rays of one
  // probe into another probe's texels (or out of the texture, where the blend's reads come back NaN).
  const uint3  coordinate    = DDGIGetRayDataTexelCoords(int(rayIndex), int(probeIndex), volume);

  // The ray walks until something stops it: an alpha masked card it can see through is left behind, and
  // the loop is bounded so a stack of them cannot cost the frame its time.
  float travelled = 0.0f;
  for (uint step = 0; step <= DDGI_PROBE_MAX_ALPHA_HITS; ++step)
  {
    RayDesc ray;
    ray.Origin    = probePosition + directionW * (volume.probeViewBias + travelled);
    ray.Direction = directionW;
    ray.TMin      = 0.0f;
    ray.TMax      = max(volume.probeMaxRayDistance - travelled, 1.0e-3f);

    RayQuery<RAY_FLAG_NONE> query;
    query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, 0xFF, ray);
    while (query.Proceed())
    {
    }

    if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
    {
      // The radiance has no negative half, and the blending kernel tone maps what a ray carries with
      // pow(x, 1/gamma) - which is a NaN for a negative texel, poisoning the probe and everything that
      // samples it. The atmosphere's cube can hand back a hair below zero, so the ray clamps what it
      // writes instead of trusting the source.
      float3 sky = max(g_environmentRadiance.SampleLevel(g_linearClampSampler, directionW, 0).rgb, 0.0f);
      if (g_frameData.renderMode == RENDER_MODE_NIGHT)
        sky *= NIGHT_ENVIRONMENT_INTENSITY;
      DDGIStoreProbeRayMiss(g_probeRayData, coordinate, volume, sky);
      return;
    }

    const float  hitDistance = travelled + query.CommittedRayT();
    const float3 hitPosition = probePosition + directionW * hitDistance;

    const GpuRtInstanceData instanceData = g_rtInstances[query.CommittedInstanceID()];
    const GpuMaterialData   material     = g_materials[instanceData.materialIndex];

    float3 normalW = float3(0.0f, 1.0f, 0.0f);
    float  alpha   = 1.0f;
    const float3 radiance = max(shadeProbeHit(query, directionW, hitPosition, instanceData, material, normalW, alpha), 0.0f);

    if (dot(normalW, directionW) > 0.0f)
    {
      // Seen from behind: the probe is inside the geometry this surface belongs to. What the ray carries
      // back is the distance, not the light - the blending drops backface samples, and both the
      // relocation and the classification read this sign to tell a probe in a wall from one in the open.
      DDGIStoreProbeRayBackfaceHit(g_probeRayData, coordinate, volume, hitDistance);
      return;
    }

    if (alpha < material.alphaCutoff && step < DDGI_PROBE_MAX_ALPHA_HITS)
    {
      // The card let the ray through: step just past it and keep looking behind it.
      travelled = hitDistance + DDGI_PROBE_ALPHA_STEP;
      continue;
    }

    DDGIStoreProbeRayFrontfaceHit(g_probeRayData, coordinate, volume, radiance, hitDistance);
    return;
  }
}
