#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "Include/Utils.hlsli"

// The camera helpers (the far plane position of a screen ray, the view depth of a depth buffer value)
// come with the atmosphere header; this shader needs neither the sky nor the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>
#include "Include/Octahedral.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

RaytracingAccelerationStructure g_sceneTlas : register(t0);
Texture2D<float> g_sceneDepth : register(t1);
Texture2D<float4> g_gBufferNormalTangent : register(t2);
Texture2D<uint> g_gBufferMaterial : register(t3);
StructuredBuffer<GpuMaterialData> g_materials : register(t4);
StructuredBuffer<GpuRtInstanceData> g_rtInstances : register(t5);
ByteAddressBuffer g_rtVertices : register(t6);
ByteAddressBuffer g_rtIndices : register(t7);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

Texture2D g_textures[] : register(t0, space1);

RWTexture2D<float> g_rtShadow : register(u0);

// The material texture lookup is the one the surface evaluation uses.
#include "Include/MaterialSampling.hlsli"

// One shadow ray per pixel towards the sun, over the surfaces the geometry pass stored. Inline ray
// queries have no any-hit shaders, so an alpha masked hit is tested here: the ray is committed by the
// traversal (the structures are opaque), the hit's triangle is looked up in the ray tracing vertex and
// index buffers, and a hit whose alpha falls below the material's cutoff is left behind and the ray
// continues. Anything else on the way counts as an occluder.
[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const uint2 pixel = dispatchThreadId.xy;
  if (any(pixel >= (uint2)g_frameData.resolution))
    return;

  const float depth = g_sceneDepth.Load(int3(pixel, 0));
  float shadow      = 1.0f;

  if (depth < 1.0f && g_frameData.sun.directionAndIntensity.w > 0.0f)
  {
    const float2 uv             = (float2(pixel) + 0.5f) / g_frameData.resolution;
    const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
    const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);
    const float3 viewForward    = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);

    // The projection maps a view depth to depth = A * (1 - near / viewDepth), with A at proj[2][2] and
    // -near * A at proj[3][2] (the frame stores the camera's row major matrix transposed and the shader
    // loads it back transposed, so the projection arrives as it was built); solving that for the view
    // depth keeps the far plane out of the picture.
    const float projectionA = g_frameData.renderCamera.proj[2][2];
    const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;
    const float viewDepth   = nearPlane / max(1.0f - depth / projectionA, 1e-6f);

    const float3 positionW = cameraPosition + rayDirection * (viewDepth / max(dot(rayDirection, viewForward), 1e-3f));
    // Double-sided lighting shades backfaces with the flipped normal, and the bias has to lift the
    // ray off the same side: an unflipped normal pushes the origin behind a backface and the ray
    // self-hits through normal quantization - every backface in shadow.
    const uint materialAndFlags = g_gBufferMaterial.Load(int3(pixel, 0));
    const bool isFrontFace      = ((materialAndFlags >> 17) & 1u) == 0;
    const float3 normalW        = decodeOctahedral(g_gBufferNormalTangent.Load(int3(pixel, 0)).xy) * (isFrontFace ? 1.0f : -1.0f);
    const float3 toSun     = -normalize(g_frameData.sun.directionAndIntensity.xyz);

    // The bias lifts the ray off the surface it starts on, so a surface does not shadow itself through
    // the quantization of its own depth and normal.
    float3 rayOrigin = positionW + normalW * RT_SHADOW_NORMAL_BIAS;

    for (uint step = 0; step <= RT_SHADOW_MAX_ALPHA_HITS; ++step)
    {
      RayDesc ray;
      ray.Origin    = rayOrigin;
      ray.Direction = toSun;
      ray.TMin      = 0.0f;
      ray.TMax      = RT_SHADOW_MAX_DISTANCE;

      RayQuery<RAY_FLAG_NONE> query;
      query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, 0xFF, ray);
      while (query.Proceed())
      {
      }

      if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
        break;

      const uint instanceId       = query.CommittedInstanceID();
      const GpuRtInstanceData instanceData = g_rtInstances[instanceId];
      const GpuMaterialData material       = g_materials[instanceData.materialIndex];

      bool occludes = true;
      // The raster cascades draw the opaque list only: the culling routes alpha blended and
      // transmissive surfaces (window glass among them) past it, so they never shade the scene.
      // The traced shadows have to agree with that, or every window turns into a solid caster.
      if (material.flags & (MATERIAL_FLAG_TRANSPARENT | MATERIAL_FLAG_TRANSMISSIVE))
      {
        occludes = false;
      }
      else if (material.flags & MATERIAL_FLAG_ALPHA_MASK)
      {
        // The ray tracing vertices carry positions and the first UV set: interpolate the hit's uv0
        // from the triangle the hit reports and compare the alpha at it with the same cutoff the
        // raster path clips at. A material that samples through its second UV set cannot be tested
        // here - the ray tracing geometry holds one set - so it is tested in the first one.
        const uint primitiveIndex = query.CommittedPrimitiveIndex();
        const uint indexBase      = instanceData.indexOffsetBytes + primitiveIndex * 12;
        const uint index0         = g_rtIndices.Load(indexBase + 0);
        const uint index1         = g_rtIndices.Load(indexBase + 4);
        const uint index2         = g_rtIndices.Load(indexBase + 8);

        const uint stride   = sizeof(float) * RT_VERTEX_STRIDE_FLOATS;
        const uint uvOffset = sizeof(float) * 3;

        const float2 uv0 = float2(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset),
                                  g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index0 * stride + uvOffset + 4));
        const float2 uv1 = float2(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride + uvOffset),
                                  g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index1 * stride + uvOffset + 4));
        const float2 uv2 = float2(g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride + uvOffset),
                                  g_rtVertices.Load<float>(instanceData.vertexOffsetBytes + index2 * stride + uvOffset + 4));

        const float2 barycentrics = query.CommittedTriangleBarycentrics();
        const float2 uv           = uv0 * (1.0f - barycentrics.x - barycentrics.y) + uv1 * barycentrics.x + uv2 * barycentrics.y;

        const float2 textureUv = resolveMaterialUv(uv, uv, material.baseColorTransform);
        const float  alpha     = sampleMaterialTexture(material.baseColorTextureIndex, textureUv, material.flags).a;
        occludes               = alpha >= material.alphaCutoff;
      }

      if (occludes)
      {
        shadow = 0.0f;
        break;
      }

      // The hit let the light through: continue behind it, bounded, because a bush is many cards deep.
      rayOrigin = rayOrigin + toSun * (query.CommittedRayT() + RT_SHADOW_RETRACE_EPSILON);
    }
  }

  g_rtShadow[pixel] = shadow;
}
