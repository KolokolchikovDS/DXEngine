#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "Include/Utils.hlsli"

#define ML_NAMESPACE
#include "Include/ml.hlsli"
#include "Include/Pbr.hlsli"
#include "Include/Clouds.hlsli"

cbuffer PushConstants : register(b0)
{
  uint g_drawListIndex;
  uint g_materialClass; // MATERIAL_CLASS_* : which side of the list this dispatch draws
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
SamplerComparisonState g_shadowSampler : register(s4);

Texture2D g_textures[] : register(t0, space1);
Texture2D<float> g_sunShadowMap : register(t8);
Texture2D<float> g_localShadowAtlas : register(t9);
Texture2D<float> g_ssaoHistory : register(t10);
TextureCube<float4> g_environmentRadiance : register(t11);
TextureCube<float4> g_environmentIrradiance : register(t12);
Texture2D<float4> g_sceneColorCopy : register(t13);
StructuredBuffer<float> g_hzbPrev : register(t14);
Texture2D<float> g_cloudShadowMap : register(t15);

// The shared surface evaluation reads the bindings above (materials, the texture table, the samplers,
// the SSAO history and the HZB), so it is included once they are declared.
#include "Include/Surface.hlsli"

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
  float instanceScale : TEXCOORD8;
};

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
  float instanceScale : TEXCOORD8;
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

  GpuMaterialData material = g_materials[meshletRi.materialIndex];

  // A transmissive surface is a single thin interface: both of its sides fall into the same blended
  // pixel, and the far one would refract as if the light entered the material from behind, so it is
  // rejected by the software backface cull whatever the material's doubleSided flag says.
  bool msDoubleSided = (material.flags & MATERIAL_FLAG_DOUBLE_SIDED) != 0 &&
                       (material.flags & MATERIAL_FLAG_TRANSMISSIVE) == 0;

  // The opaque list is dispatched once per material class: single-sided geometry draws with the
  // hardware backface cull, two-sided materials with the cull-free pipeline. Each dispatch emits
  // only its own class, so the union is the whole list.
  const bool materialClassMatches = (g_materialClass == MATERIAL_CLASS_ALL) ||
                                    (msDoubleSided == (g_materialClass == MATERIAL_CLASS_DOUBLE_SIDED));

  uint2 vertexTriangleCount = calcVertexTriangleCount(meshletRi.packedCounts, isValidMeshlet && materialClassMatches);
  uint vertexCount = vertexTriangleCount.x;
  uint triangleCount = vertexTriangleCount.y;
  
  SetMeshOutputCounts(vertexCount, triangleCount);
  
  float4x4 instanceMvp = g_visibleInstanceMatrices[meshletRi.instanceIdx].mvp;
  float4x4 world       = g_visibleInstanceMatrices[meshletRi.instanceIdx].world;

  // A negative determinant mirrors the instance (glTF negative scale), which inverts the projected
  // winding: emitting those triangles reversed keeps the software cull, the rasterizer cull and
  // SV_IsFrontFace consistent with the instance's face orientation.
  const bool mirroredInstance = determinant((float3x3)world) < 0.0f;

  // KHR_materials_volume specifies the thickness in the mesh's coordinate space, so the instance
  // scale turns it into the world space path the refracted ray travels inside the material.
  const float instanceScale = length(world[0].xyz);

  uint materialIndex = meshletRi.materialIndex;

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
    vertices[gtid].instanceScale = instanceScale;
  }

  // The vertex positions above are produced by other lanes of the same mesh workgroup;
  // synchronize the groupshared clip cache before the primitive culling reads it.
  GroupMemoryBarrierWithGroupSync();

  [flatten] if (gtid < triangleCount)
  {
    uint triangleIndex = meshletRi.triangleOffset + gtid;
    uint3 unpackedTri  = unpackTriangle(g_meshletTriangles[triangleIndex]);

    if (mirroredInstance)
      unpackedTri = unpackedTri.xzy;

    triangles[gtid]       = unpackedTri;
    primitives[gtid].cull = cullPrimitive(unpackedTri, msDoubleSided);
  }
}

// Motion vectors compare the unjittered projections of the current and previous frames:
// jitter is applied only at the rasterization stage and must not leak into the vectors.
float2 calcMotionVector(float3 positionW)
{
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

#ifdef RT_GBUFFER

// G-buffer variant: the same geometry stage, a pixel stage that stores what the deferred shading pass
// needs to evaluate the material again - both texture coordinate sets, the interpolated normal and
// tangent, and the material index. The material itself is not resolved here: clearcoat, sheen,
// anisotropy and the specular extensions all have to shade exactly as they do in the forward path, and
// the only way to guarantee that is for both paths to run one implementation over one set of inputs.
struct PSOutput
{
  float4 gbuffer0 : SV_TARGET0; // uv (base), uv1
  float4 gbuffer1 : SV_TARGET1; // world normal (octahedral), world tangent (octahedral)
  uint   gbuffer2 : SV_TARGET2; // material index, tangent sign, facing flag
  float2 motionVector : SV_TARGET3;
};

float2 encodeOctahedral(float3 direction)
{
  const float3 normalized = normalize(direction);
  const float  denominator = max(1.0f, abs(normalized.x) + abs(normalized.y) + abs(normalized.z));
  float2 octahedral = normalized.xy / denominator;
  if (normalized.z < 0.0f)
    octahedral = (1.0f - abs(octahedral.yx)) * select(1.0f, -1.0f, octahedral >= 0.0f);
  return octahedral * 0.5f + 0.5f;
}

PSOutput PS(PixelInput input)
{
  PSOutput output;
  output.motionVector = 0.0f;

  // The alpha mask is a rasterization decision: the forward path clips it before it shades, so the
  // variant has to clip it before it stores a surface, or the deferred path would shade leaves.
  GpuMaterialData material = g_materials[input.materialIndex];
  float2 baseColorUv       = resolveMaterialUv(input.uv, input.uv1, material.baseColorTransform);
  float4 baseColorSample   = sampleMaterialTexture(material.baseColorTextureIndex, baseColorUv, material.flags);
  if (material.flags & MATERIAL_FLAG_ALPHA_MASK)
    clip(baseColorSample.a - material.alphaCutoff);

  // The material index occupies the low 16 bits; the facing and tangent sign flags sit above it, so a
  // 32-bit target carries the whole surface identity of the pixel.
  output.gbuffer0 = float4(input.uv, input.uv1);
  output.gbuffer1 = float4(encodeOctahedral(input.normalW), encodeOctahedral(input.tangentW));
  output.gbuffer2 = input.materialIndex | (input.tangentSign > 0.0f ? 0u : 1u) << 16u | (input.isFrontFace ? 0u : 1u) << 17u;

  if (g_frameData.renderMode == RENDER_MODE_MOTION_VECTORS || g_frameData.renderMode == RENDER_MODE_LIT ||
      g_frameData.renderMode == RENDER_MODE_NIGHT)
    output.motionVector = calcMotionVector(input.posW);

  return output;
}

#else

struct PSOutput
{
  float4 color : SV_TARGET0;
  float2 motionVector : SV_TARGET1;
  float4 normal : SV_TARGET2;
};

PSOutput PS(PixelInput input)
{
  PSOutput output;
  output.motionVector = 0.0f;
  output.normal       = float4(0.5f, 0.5f, 1.0f, 1.0f);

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

  // Double-sided lighting: backfaces shade with the flipped geometric normal so both
  // sides receive light; the TBN frame built below follows automatically.
  float3 shadingNormal = flipNormalForBackface(normalize(input.normalW), input.isFrontFace);

  if (g_frameData.renderMode == RENDER_MODE_NORMALS)
  {
    output.color  = float4(shadingNormal * 0.5f + 0.5f, 1);
    output.normal = packViewNormal(shadingNormal, g_frameData.renderCamera.view);
    return output;
  }

  // The lit modes and the motion-vector debug view need real vectors; every other debug mode
  // leaves them at zero.
  if (g_frameData.renderMode == RENDER_MODE_MOTION_VECTORS ||
      g_frameData.renderMode == RENDER_MODE_LIT ||
      g_frameData.renderMode == RENDER_MODE_NIGHT)
    output.motionVector = calcMotionVector(input.posW);

  SurfaceInputs surfaceInputs;
  surfaceInputs.uv            = input.uv;
  surfaceInputs.uv1           = input.uv1;
  surfaceInputs.normalW       = input.normalW;
  surfaceInputs.tangentW      = input.tangentW;
  surfaceInputs.tangentSign   = input.tangentSign;
  surfaceInputs.posW          = input.posW;
  surfaceInputs.materialIndex = input.materialIndex;
  surfaceInputs.instanceScale = input.instanceScale;
  surfaceInputs.isFrontFace   = input.isFrontFace;

  SurfaceData surface = loadSurface(surfaceInputs);

  // KHR_materials_unlit: base color (+ emissive) with no lighting, AO, or normal mapping.
  if (surface.unlit)
  {
    output.color  = surface.unlitColor;
    output.normal = packViewNormal(surface.shadingNormal, g_frameData.renderCamera.view);
    return output;
  }

  output.normal = packViewNormal(surface.shadingNormal, g_frameData.renderCamera.view);

  float3 ambient =
      calcEnvironmentIbl(surface.pbr, surface.shadingNormal, surface.coatNormal, surface.viewDir, surface.ao, g_environmentRadiance, g_environmentIrradiance, g_linearClampSampler);

  // KHR_materials_transmission: the surface answers part of the light with what it transmits instead of
  // a diffuse reflection (the diffuse part is already scaled down by the same amount in
  // resolvePbrMaterial). The transmitted light comes from the frame copy, read where the refracted ray
  // leaves the volume; outside the screen the environment cubemap stands in for it.
  if (surface.pbr.transmission > 0.0f)
  {
    const float  worldThickness = surface.thickness * input.instanceScale;
    const float3 direction      = transmittedDirection(surface.shadingNormal, surface.viewDir, surface.material.ior, worldThickness > 0.0f);
    const float4 exitClip       = mul(float4(input.posW + direction * worldThickness, 1.0f), g_frameData.renderCamera.viewProj);

    float2 backgroundUv     = float2(0.0f, 0.0f);
    float  backgroundWeight = 0.0f;
    if (exitClip.w > 0.0f)
    {
      backgroundUv     = float2(exitClip.x / exitClip.w * 0.5f + 0.5f, 0.5f - exitClip.y / exitClip.w * 0.5f);
      backgroundWeight = (all(backgroundUv >= 0.0f) && all(backgroundUv <= 1.0f)) ? 1.0f : 0.0f;
    }

    // Microfacets refract in different directions, so roughness blurs the transmitted image: the
    // roughness picks a level of the copy's mip chain, as the reference viewer blurs the background it
    // refracts.
    const float  backgroundMip = surface.pbr.linearRoughness * (TRANSMISSION_BACKGROUND_MIPS - 1);
    const float3 background    = g_sceneColorCopy.SampleLevel(g_linearClampSampler, saturate(backgroundUv), backgroundMip).rgb;

    ambient += calcTransmittedEnvironment(
        surface.pbr, surface.material, surface.shadingNormal, surface.viewDir, worldThickness, background, backgroundWeight,
        g_environmentRadiance, g_linearClampSampler);
  }

  float viewZ = mul(float4(input.posW, 1.0f), g_frameData.renderCamera.view).z;
  float sunShadowFactor = calcSunShadowFactor(
      input.posW, surface.shadingNormal, viewZ, g_frameData.sunCascades, g_frameData.sunCascadeCount, g_sunShadowMap, g_shadowSampler);
  // The clouds take their share of the same sun: the map holds what the light has left after the
  // layer on its way down to this spot of the ground (see the cloud shadow pass).
  sunShadowFactor *= cloudLayerShadow(input.posW,
                                      g_cloudShadowMap,
                                      g_linearClampSampler,
                                      float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ),
                                      g_frameData.cloudShadowExtent,
                                      g_frameData.cloudShadowsEnabled != 0);
  float3 direct = calcDirectLighting(
      surface.pbr, surface.shadingNormal, surface.coatNormal, surface.viewDir, input.posW, g_frameData.sun, g_frameData.lights,
      g_frameData.lightCount, g_frameData.renderMode, sunShadowFactor, g_frameData.localShadowCasters,
      g_frameData.localShadowCasterCount, g_localShadowAtlas, g_shadowSampler);

  output.color = composeShadedColor(direct, ambient, surface.emissive, surface.alpha);
  return output;
}

#endif
