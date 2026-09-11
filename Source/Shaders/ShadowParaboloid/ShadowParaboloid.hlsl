#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include <Include/Utils.hlsli>

cbuffer PushConstants : register(b0)
{
  uint g_drawListIndex;
  uint g_casterIndex;
  uint g_faceIndex; // 0 = front (+Z hemisphere), 1 = back (-Z, folded forward)
};

cbuffer ConstantBuffer : register(b1)
{
  FrameData g_frameData;
}

ByteAddressBuffer g_vertexPos : register(t0);
StructuredBuffer<uint> g_meshletTriangles : register(t1);
StructuredBuffer<MeshletRenderItem> g_meshletRenderItems : register(t2);
StructuredBuffer<InstanceMatrices> g_visibleInstanceMatrices : register(t3);
ByteAddressBuffer g_frameCounters : register(t4);
ByteAddressBuffer g_vertexAttrs : register(t5);
StructuredBuffer<GpuMaterialData> g_materials : register(t6);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

Texture2D g_textures[] : register(t0, space1);

struct MeshOutput
{
  float4 posH : SV_POSITION;
  float2 uv : TEXCOORD0;
  float2 uv1 : TEXCOORD1;
  uint materialIndex : TEXCOORD2;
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

float3 loadVertexLocalPos(uint vertexIndex)
{
  uint byteOffset = vertexIndex * 8;

  uint2 packedData = g_vertexPos.Load2(byteOffset);

  return float3(
      f16tof32(packedData.x & 0xFFFF),
      f16tof32(packedData.x >> 16),
      f16tof32(packedData.y & 0xFFFF));
}

uint3 unpackTriangle(uint packedTri)
{
  uint indexA = (packedTri >> 0) & 0xFF;
  uint indexB = (packedTri >> 8) & 0xFF;
  uint indexC = (packedTri >> 16) & 0xFF;
  return uint3(indexA, indexB, indexC);
}

float2 loadVertexUV(uint vertexIndex)
{
  uint packed = g_vertexAttrs.Load(vertexIndex * 20 + 4);
  return float2(f16tof32(packed & 0xFFFF), f16tof32(packed >> 16));
}

float2 loadVertexUV1(uint vertexIndex)
{
  uint packed = g_vertexAttrs.Load(vertexIndex * 20 + 12);
  return float2(f16tof32(packed & 0xFFFF), f16tof32(packed >> 16));
}

[outputtopology("triangle")]
[numthreads(MAX_MESHLET_TRIANGLES, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint3 gid : SV_GroupID,
    out indices uint3 triangles[MAX_MESHLET_TRIANGLES],
    out vertices MeshOutput vertices[MAX_MESHLET_VERTEXES])
{
  uint linearMeshletIdx    = gid.y * MS_GROUP_X + gid.x;
  uint visibleMeshletCount = g_frameCounters.Load((g_drawListIndex == 0) ? VISIBLE_MESHLETS_COUNTER_OFFSET : VISIBLE_TRANSPARENT_MESHLETS_COUNTER_OFFSET);
  bool isValidMeshlet      = linearMeshletIdx < visibleMeshletCount;
  uint clampedMeshletIdx   = isValidMeshlet ? linearMeshletIdx : 0;

  MeshletRenderItem meshletRi = g_meshletRenderItems[clampedMeshletIdx];

  uint vertexCount   = isValidMeshlet ? (meshletRi.packedCounts & 0xFF) : 0;
  uint triangleCount = isValidMeshlet ? ((meshletRi.packedCounts >> 8) & 0xFF) : 0;

  SetMeshOutputCounts(vertexCount, triangleCount);

  LocalShadowCaster caster = g_frameData.localShadowCasters[g_casterIndex];
  float3 lightPos          = caster.lightPos.xyz;
  float invFar             = caster.lightPos.w;
  float4x4 world           = g_visibleInstanceMatrices[meshletRi.instanceIdx].world;

  [flatten] if (gtid < vertexCount)
  {
    float3 vPosL = loadVertexLocalPos(meshletRi.vertexOffset + gtid);
    float3 posW  = mul(float4(vPosL, 1.0f), world).xyz;

    // Dual-paraboloid warp in world axes: back hemisphere folds onto +Z, then
    // clip = (x, y, W * dist * invFar, W) with W = z + dist, so fixed-function
    // depth (z/w) is the linear distance over far. Small triangles keep the
    // rational interpolation error negligible. Y renders up, the sampler mirrors it.
    float3 rel  = posW - lightPos;
    float dist  = length(rel);
    float axisZ = (g_faceIndex == 0) ? rel.z : -rel.z;
    float wClip = max(axisZ + dist, 1e-4f);

    vertices[gtid].posH          = float4(rel.x, rel.y, wClip * dist * invFar, wClip);
    vertices[gtid].uv            = loadVertexUV(meshletRi.vertexOffset + gtid);
    vertices[gtid].uv1           = loadVertexUV1(meshletRi.vertexOffset + gtid);
    vertices[gtid].materialIndex = meshletRi.materialIndex;
  }

  [flatten] if (gtid < triangleCount)
  {
    uint triangleIndex = meshletRi.triangleOffset + gtid;
    triangles[gtid]    = unpackTriangle(g_meshletTriangles[triangleIndex]);
  }
}

struct PSOutput
{
  float4 color : SV_TARGET0;
  float2 motionVector : SV_TARGET1;
};

PSOutput PS(MeshOutput input)
{
  PSOutput output;
  output.color        = float4(0.0f, 0.0f, 0.0f, 0.0f);
  output.motionVector = 0.0f;

  // Alpha-tested materials must not write depth for discarded fragments,
  // otherwise cutout holes cast solid shadows. The color targets are dummies.
  GpuMaterialData material = g_materials[input.materialIndex];
  if (material.flags & MATERIAL_FLAG_ALPHA_MASK)
  {
    float2 baseColorUv = resolveMaterialUv(input.uv, input.uv1, material.baseColorTransform);
    float alpha = sampleMaterialTexture(material.baseColorTextureIndex, baseColorUv, material.flags).a;
    clip(alpha - material.alphaCutoff);
  }
  return output;
}
