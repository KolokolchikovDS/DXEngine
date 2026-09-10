#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "Include/Utils.hlsli"

#define ML_NAMESPACE
#include "Include/ml.hlsli"

cbuffer PushConstants : register(b0)
{
  uint g_drawListIndex;
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}


ByteAddressBuffer g_vertexPos : register(t0);
ByteAddressBuffer g_vertexAttrs : register(t1);
StructuredBuffer<uint> g_meshletTriangles : register(t2);
StructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(t3);
StructuredBuffer<InstanceMatrices> g_visibleInstanceMatrices : register(t4);
ByteAddressBuffer g_frameCounters : register(t5);
StructuredBuffer<GpuMaterialData> g_materials : register(t6);
StructuredBuffer<MeshletRenderItem> g_transparentMeshletRenderItems : register(t7);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

Texture2D g_textures[] : register(t0, space1);

struct MeshOutput
{
  float4 posH : SV_POSITION;
  float2 uv : TEXCOORD0;
  float3 normalW : TEXCOORD1;
  float3 posW : TEXCOORD2;
  uint materialIndex : TEXCOORD3;
  float3 debugColor : TEXCOORD4;
  float3 tangentW : TEXCOORD5;
  float tangentSign : TEXCOORD6;
  float2 uv1 : TEXCOORD7;
};

float4 sampleMaterialTexture(uint textureIndex, float2 uv, uint materialFlags)
{
  Texture2D tex = g_textures[textureIndex];
  if (materialFlags & MATERIAL_FLAG_SAMPLER_POINT)
  {
    if (materialFlags & MATERIAL_FLAG_SAMPLER_CLAMP)
      return tex.Sample(g_pointClampSampler, uv);
    return tex.Sample(g_pointWrapSampler, uv);
  }
  if (materialFlags & MATERIAL_FLAG_SAMPLER_CLAMP)
    return tex.Sample(g_linearClampSampler, uv);
  return tex.Sample(g_linearSampler, uv);
}

struct PrimitiveOutput
{
  bool cull : SV_CullPrimitive;
};

// Pixel-stage view of MeshOutput: identical user semantics plus the rasterizer-provided
// facing flag (a mesh shader cannot write SV_IsFrontFace, so it lives only on this struct).
struct PixelInput
{
  float4 posH : SV_POSITION;
  float2 uv : TEXCOORD0;
  float3 normalW : TEXCOORD1;
  float3 posW : TEXCOORD2;
  uint materialIndex : TEXCOORD3;
  float3 debugColor : TEXCOORD4;
  float3 tangentW : TEXCOORD5;
  float tangentSign : TEXCOORD6;
  float2 uv1 : TEXCOORD7;
  bool isFrontFace : SV_IsFrontFace;
};

groupshared float3 gs_vertexClip[64];

float3 loadVertexLocalPos(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 8;

  uint2 packedData = g_vertexPos.Load2(byteOffset);

  return float3(
      f16tof32(packedData.x & 0xFFFF),
      f16tof32(packedData.x >> 16),
      f16tof32(packedData.y & 0xFFFF));
}

float2 loadVertexUV(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 20 + 4;

  uint packed = g_vertexAttrs.Load(byteOffset);

  return float2(f16tof32(packed & 0xFFFF), f16tof32(packed >> 16));
}

float2 loadVertexUV1(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 20 + 12;

  uint packed = g_vertexAttrs.Load(byteOffset);

  return float2(f16tof32(packed & 0xFFFF), f16tof32(packed >> 16));
}

float3 loadVertexNormal(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 20;

  uint packed = g_vertexAttrs.Load(byteOffset);

  float3 normal;
  normal.x = (float)((int)(packed & 0x3FF) - 511) / 511.0f;
  normal.y = (float)((int)((packed >> 10) & 0x3FF) - 511) / 511.0f;
  normal.z = (float)((int)((packed >> 20) & 0x3FF) - 511) / 511.0f;
  return normal;
}

float tangentSign(uint vertexIndex)
{
  uint packed = g_vertexAttrs.Load(vertexIndex * 20);
  return ((packed >> 30) & 1u) ? -1.0f : 1.0f;
}

float3 loadVertexTangent(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 20 + 8;

  uint packed = g_vertexAttrs.Load(byteOffset);
  float2 oct = float2((packed & 0xFF) / 127.0f - 1.0f, ((packed >> 8) & 0xFF) / 127.0f - 1.0f);

  float3 tangent = float3(oct, 1.0f - abs(oct.x) - abs(oct.y));
  if (tangent.z < 0.0f)
    tangent.xy = (1.0f - abs(tangent.yx)) * select(1.0f, -1.0f, tangent.xy < 0.0f);
  return normalize(tangent);
}

float3 calcSunLighting(float3 albedo, float3 rf0, float3 normal, float3 viewDir, float linearRoughness)
{
  SunData sun = g_frameData.sun;

  float3 lightDir = -normalize(sun.directionAndIntensity.xyz);

  float3 cDiff;
  float3 cSpec;
  ml::BRDF::DirectLighting(normal, lightDir, viewDir, rf0, linearRoughness, cDiff, cSpec);

  return (cDiff * albedo + cSpec) * sun.colorAndPadding.xyz * sun.directionAndIntensity.w;
}

float3 calcLocalLighting(float3 albedo, float3 rf0, float3 normal, float3 viewDir, float3 posW, float linearRoughness)
{
  float3 color = 0.0f;

  for (uint i = 0; i < g_frameData.lightCount; ++i)
  {
    LightData light = g_frameData.lights[i];

    float3 lightDir;
    float atten = 1.0f;

    float3 toLight = light.positionAndRange.xyz - posW;
    float dist     = length(toLight);
    if (light.positionAndRange.w > 0.0f && dist > light.positionAndRange.w)
      continue;
    lightDir       = toLight / max(dist, 1e-4f);
    atten          = 1.0f / (1.0f + dist * dist);

    if (asuint(light.typeAndAngles.y) == LIGHT_TYPE_SPOT)
    {
      float cosAng = dot(-lightDir, normalize(light.directionAndIntensity.xyz));
      float inner  = cos(light.colorAndAngles.w);
      float outer  = cos(light.typeAndAngles.x);
      atten *= saturate((cosAng - outer) / max(inner - outer, 1e-4f));
    }

    float3 cDiff;
    float3 cSpec;
    ml::BRDF::DirectLighting(normal, lightDir, viewDir, rf0, linearRoughness, cDiff, cSpec);

    color += (cDiff * albedo + cSpec) * light.colorAndAngles.rgb * light.directionAndIntensity.w * atten;
  }

  return color;
}

float4 processVertexToH(float3 vPosL, float4x4 instanceMvp)
{
  float4 clipPos = mul(float4(vPosL, 1.0), instanceMvp);

  // Temporal upscalers render the frame at a subpixel offset that changes every frame; the
  // offset is applied here, at the rasterization stage, so culling and motion vectors stay
  // unjittered (motion vectors must not contain the jitter).
  if (any(g_frameData.jitterOffset != 0.0f))
  {
    clipPos.x += (g_frameData.jitterOffset.x * 2.0f / g_frameData.resolution.x) * clipPos.w;
    clipPos.y -= (g_frameData.jitterOffset.y * 2.0f / g_frameData.resolution.y) * clipPos.w;
  }

  return clipPos;
}

void processVertexToClip(float4 vPosH, uint gtid)
{
  if (vPosH.w > 0)
    gs_vertexClip[gtid] = float3((vPosH.xy / vPosH.w * 0.5 + float2(0.5f, 0.5f)) * g_frameData.resolution, vPosH.w);
  else
    gs_vertexClip[gtid] = float3(0, 0, vPosH.w);
}

uint3 unpackTriangle(uint packedTri)
{
  uint indexA = (packedTri >> 0) & 0xFF;
  uint indexB = (packedTri >> 8) & 0xFF;
  uint indexC = (packedTri >> 16) & 0xFF;
  return uint3(indexA, indexB, indexC);
}

bool cullPrimitive(uint3 unpackedTri, bool materialDoubleSided)
{
  uint indexA = unpackedTri.x;
  uint indexB = unpackedTri.y;
  uint indexC = unpackedTri.z;

  bool culled = false;

  float2 clipA = gs_vertexClip[indexA].xy;
  float2 clipB = gs_vertexClip[indexB].xy;
  float2 clipC = gs_vertexClip[indexC].xy;

  float2 edgeB = clipB - clipA;
  float2 edgeC = clipC - clipA;

  // In the culling preview the render camera may look at the back of the geometry, so the
  // software backface rejection must be disabled together with the rasterizer backface cull.
  bool doubleSided = materialDoubleSided || (g_frameData.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0;
  culled = culled || (doubleSided ? false : (edgeB.x * edgeC.y > edgeB.y * edgeC.x));

  float2 bmin  = min(clipA, min(clipB, clipC));
  float2 bmax  = max(clipA, max(clipB, clipC));
  float sbprec = 1.0 / 256.0;

  culled = culled || (
             round(bmin.x - sbprec) == round(bmax.x) ||
             round(bmin.y) == round(bmax.y + sbprec));

  culled = culled && (
             gs_vertexClip[indexA].z > 0 &&
             gs_vertexClip[indexB].z > 0 &&
             gs_vertexClip[indexC].z > 0);
  return culled;
}

uint2 calcVertexTriangleCount(uint packedCounts, bool isValidMeshlet)
{
  uint realVertexCount   = packedCounts & 0xFF;
  uint realTriangleCount = (packedCounts >> 8) & 0xFF;

  uint vertexCount   = isValidMeshlet ? realVertexCount : 0;
  uint triangleCount = isValidMeshlet ? realTriangleCount : 0;
  
  return uint2(vertexCount, triangleCount);
}

[outputtopology("triangle")]
[numthreads(MAX_MESHLET_TRIANGLES, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint3 gid : SV_GroupID,
    out indices uint3 triangles[MAX_MESHLET_TRIANGLES],
    out vertices MeshOutput vertices[MAX_MESHLET_VERTEXES],
    out primitives PrimitiveOutput primitives[MAX_MESHLET_TRIANGLES])
{
  uint linearMeshletIdx    = gid.y * MS_GROUP_X + gid.x;
  uint visibleMeshletCount = g_frameCounters.Load((g_drawListIndex == 0) ? VISIBLE_MESHLETS_COUNTER_OFFSET : VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET);
  bool isValidMeshlet      = linearMeshletIdx < visibleMeshletCount;
  uint clampedMeshletIdx   = isValidMeshlet ? linearMeshletIdx : 0;

  MeshletRenderItem meshletRi;
  if (g_drawListIndex == 0)
    meshletRi = g_meshletRenderItems[clampedMeshletIdx];
  else
    meshletRi = g_transparentMeshletRenderItems[clampedMeshletIdx];

  uint2 vertexTriangleCount = calcVertexTriangleCount(meshletRi.packedCounts, isValidMeshlet);
  uint vertexCount = vertexTriangleCount.x;
  uint triangleCount = vertexTriangleCount.y;
  
  SetMeshOutputCounts(vertexCount, triangleCount);
  
  float4x4 instanceMvp = g_visibleInstanceMatrices[meshletRi.instanceIdx].mvp;
  float4x4 world       = g_visibleInstanceMatrices[meshletRi.instanceIdx].world;

  uint materialIndex = meshletRi.materialIndex;
  GpuMaterialData material = g_materials[materialIndex];
  bool msDoubleSided = (material.flags & MATERIAL_FLAG_DOUBLE_SIDED) != 0;

  [flatten] if (gtid < vertexCount)
  {
    float3 vPosL   = loadVertexLocalPos(meshletRi.vertexOffset + gtid);
    float4 vPosH   = processVertexToH(vPosL, instanceMvp);
    float3 normalL = loadVertexNormal(meshletRi.vertexOffset + gtid);
    processVertexToClip(vPosH, gtid);

    vertices[gtid].posH          = vPosH;
    vertices[gtid].uv            = loadVertexUV(meshletRi.vertexOffset + gtid);
    vertices[gtid].uv1           = loadVertexUV1(meshletRi.vertexOffset + gtid);
    vertices[gtid].normalW       = normalize(mul(normalL, (float3x3)world));
    vertices[gtid].posW          = mul(float4(vPosL, 1.0f), world).xyz;
    vertices[gtid].materialIndex = materialIndex;
    vertices[gtid].debugColor    = debugColor(meshletRi.vertexOffset);
    vertices[gtid].tangentW      = normalize(mul(loadVertexTangent(meshletRi.vertexOffset + gtid), (float3x3)world));
    vertices[gtid].tangentSign   = tangentSign(meshletRi.vertexOffset + gtid);
  }

  // The vertex positions above are produced by other lanes of the same mesh workgroup;
  // synchronize the groupshared clip cache before the primitive culling reads it.
  GroupMemoryBarrierWithGroupSync();

  [flatten] if (gtid < triangleCount)
  {
    uint triangleIndex = meshletRi.triangleOffset + gtid;
    uint3 unpackedTri  = unpackTriangle(g_meshletTriangles[triangleIndex]);
    
    triangles[gtid]       = unpackedTri;
    primitives[gtid].cull = cullPrimitive(unpackedTri, msDoubleSided);
  }
}

struct MaterialParams
{
  float3 albedo;
  float3 rf0;
  float linearRoughness;
};

MaterialParams resolveMaterialParams(GpuMaterialData material, float3 baseColor, float4 mrSample)
{
  const bool hasMR = (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS) != 0;

  float roughness = material.metallicRoughnessFactor.y;
  float metalness = material.metallicRoughnessFactor.x;
  // KHR_materials_ior: dielectric F0 from the index of refraction (0.04 at the default 1.5),
  // scaled by KHR_materials_specular factor and color.
  float iorF0 = pow(saturate((material.ior - 1.0f) / (material.ior + 1.0f)), 2.0f);
  float3 dielectricRf0 = iorF0 * material.specularColorFactor.rgb * material.specularColorFactor.a;

  if (hasMR)
  {
    if (material.flags & MATERIAL_FLAG_SPEC_GLOSS)
    {
      dielectricRf0 = mrSample.rgb;
      roughness     = 1.0f - mrSample.a;
    }
    else
    {
      roughness = mrSample.g * material.metallicRoughnessFactor.y;
      metalness = mrSample.b * material.metallicRoughnessFactor.x;
    }
  }

  MaterialParams params;
  params.albedo          = baseColor * saturate(1.0f - metalness);
  params.rf0             = lerp(dielectricRf0, baseColor, metalness);
  params.linearRoughness = sqrt(saturate(roughness));
  return params;
}

float3 calcAmbient(float3 albedo, float3 normal, float ao)
{
  SunData sun = g_frameData.sun;

  const float3 groundColor = float3(SKY_AMBIENT_GROUND_R, SKY_AMBIENT_GROUND_G, SKY_AMBIENT_GROUND_B);
  const float3 skyColor    = float3(SKY_AMBIENT_SKY_R, SKY_AMBIENT_SKY_G, SKY_AMBIENT_SKY_B);

  float3 sunDir  = -normalize(sun.directionAndIntensity.xyz);
  float3 skyAmb  = lerp(groundColor, skyColor, saturate(normal.y));
  float  sunSide = SUN_AMBIENT_SCALE * saturate(dot(normal, sunDir));

  return albedo * (skyAmb + sun.colorAndPadding.xyz * sunSide) * ao;
}

float2 calcMotionVector(float3 positionW)
{
  // Motion vectors compare the unjittered projections of the current and previous frames:
  // jitter is applied only at the rasterization stage and must not leak into the vectors.
  float4 curClip  = mul(float4(positionW, 1.0f), g_frameData.renderCamera.viewProj);
  float4 prevClip = mul(float4(positionW, 1.0f), g_frameData.prevRenderViewProj);

  if (prevClip.w <= 0.0f)
    return 0.0f;

  float2 ndcCur  = curClip.xy / curClip.w;
  float2 ndcPrev = prevClip.xy / prevClip.w;

  return float2(
      (ndcPrev.x - ndcCur.x) * g_frameData.resolution.x * 0.5f,
      (ndcCur.y - ndcPrev.y) * g_frameData.resolution.y * 0.5f);
}

struct PSOutput
{
  float4 color : SV_TARGET0;
  float2 motionVector : SV_TARGET1;
};

PSOutput PS(PixelInput input)
{
  PSOutput output;
  output.motionVector = 0.0f;

  if (g_frameData.renderMode == RENDER_MODE_MESHLET_COLOR)
  {
    output.color = float4(input.debugColor, 1);
    return output;
  }

  if (g_frameData.renderMode == RENDER_MODE_WIREFRAME)
  {
    output.color = float4(0.0f, 0.0f, 0.0f, 1);
    return output;
  }

  float3 normal = normalize(input.normalW);

  // Double-sided lighting: backfaces shade with the flipped geometric normal so both
  // sides receive light; the TBN frame built below follows automatically.
  if (!input.isFrontFace)
    normal = -normal;

  if (g_frameData.renderMode == RENDER_MODE_NORMALS)
  {
    output.color = float4(normal * 0.5f + 0.5f, 1);
    return output;
  }

  // The lit modes and the motion-vector debug view need real vectors; every other debug mode
  // leaves them at zero.
  if (g_frameData.renderMode == RENDER_MODE_MOTION_VECTORS ||
      g_frameData.renderMode == RENDER_MODE_LIT ||
      g_frameData.renderMode == RENDER_MODE_NIGHT)
    output.motionVector = calcMotionVector(input.posW);

  GpuMaterialData material = g_materials[input.materialIndex];

  float2 baseColorUv = resolveMaterialUv(input.uv, input.uv1, material.baseColorTransform);
  float4 baseColorSample = sampleMaterialTexture(material.baseColorTextureIndex, baseColorUv, material.flags);

  if (material.flags & MATERIAL_FLAG_ALPHA_MASK)
    clip(baseColorSample.a - material.alphaCutoff);

  float alpha = (material.flags & MATERIAL_FLAG_TRANSPARENT) ? material.baseColorFactor.a * baseColorSample.a : 1.0f;

  float3 emissive = 0.0f;
  if (material.flags & MATERIAL_FLAG_HAS_EMISSIVE)
  {
    float2 emissiveUv = resolveMaterialUv(input.uv, input.uv1, material.emissiveTransform);
    emissive = sampleMaterialTexture(material.emissiveTextureIndex, emissiveUv, material.flags).rgb *
               material.emissiveFactor.rgb * material.emissiveStrength;
  }

  // KHR_materials_unlit: base color (+ emissive) with no lighting, AO, or normal mapping.
  if (material.flags & MATERIAL_FLAG_UNLIT)
  {
    output.color = float4(baseColorSample.rgb * material.baseColorFactor.rgb + emissive, alpha);
    return output;
  }

  float2 mrUv = resolveMaterialUv(input.uv, input.uv1, material.metallicRoughnessTransform);
  float4 mrSample = (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS)
                        ? sampleMaterialTexture(material.metallicRoughnessTextureIndex, mrUv, material.flags)
                        : float4(0.0f, 0.0f, 0.0f, 0.0f);

  const MaterialParams params = resolveMaterialParams(material, baseColorSample.rgb * material.baseColorFactor.rgb, mrSample);

  if (material.flags & MATERIAL_FLAG_HAS_NORMAL)
  {
    float2 normalUv = resolveMaterialUv(input.uv, input.uv1, material.normalTransform);
    float3 tangent   = normalize(input.tangentW);
    float3 bitangent = normalize(cross(normal, tangent)) * input.tangentSign;
    float3 normalSample = sampleMaterialTexture(material.normalTextureIndex, normalUv, material.flags).xyz * 2.0f - 1.0f;
    normalSample.xy    *= material.normalScale;
    normalSample.z      = sqrt(saturate(1.0f - dot(normalSample.xy, normalSample.xy)));
    normal = normalize(mul(normalSample, float3x3(tangent, bitangent, normal)));
  }

  float3 viewDir = normalize(g_frameData.renderCameraPosition.xyz - input.posW);

  float ao = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_OCCLUSION)
  {
    float2 occlusionUv = resolveMaterialUv(input.uv, input.uv1, material.occlusionTransform);
    float occlusionSample = sampleMaterialTexture(material.occlusionTextureIndex, occlusionUv, material.flags).r;
    ao = 1.0f + material.occlusionStrength * (occlusionSample - 1.0f);
  }

  float3 ambient = calcAmbient(params.albedo, normal, ao);
  float3 lit = (g_frameData.renderMode == RENDER_MODE_LIT)
                   ? calcSunLighting(params.albedo, params.rf0, normal, viewDir, params.linearRoughness)
                   : calcLocalLighting(params.albedo, params.rf0, normal, viewDir, input.posW, params.linearRoughness);

  output.color = float4(ambient + lit + emissive, alpha);
  return output;
}