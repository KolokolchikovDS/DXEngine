#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"
#include "Include/Utils.hlsli"

// The camera helpers (the far plane position of a screen ray, the view depth of a depth buffer value)
// come with the atmosphere header; this shader needs neither the sky nor the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

// The material evaluation and the BRDF want the meshlet math library (ml::) the same way the forward
// pixel shader brings it in.
#define ML_NAMESPACE
#include "Include/ml.hlsli"
#include "Include/Pbr.hlsli"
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
Texture2D<float> g_sunShadowMap : register(t5);
Texture2D<float> g_localShadowAtlas : register(t6);
Texture2D<float> g_ssaoHistory : register(t7);
TextureCube<float4> g_environmentRadiance : register(t8);
TextureCube<float4> g_environmentIrradiance : register(t9);
Texture2D<float4> g_sceneColorCopy : register(t10);
StructuredBuffer<float> g_hzbPrev : register(t11);
Texture2D<float> g_cloudShadowMap : register(t12);
Texture2D<float> g_rtShadow : register(t13);
// The direct light of the resampled path, read instead of shading the sun and the local lights while
// the resampling is on.
Texture2D<float4> g_rtDiLighting : register(t14);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);
SamplerComparisonState g_shadowSampler : register(s4);

Texture2D g_textures[] : register(t0, space1);

// The shared surface evaluation reads the bindings above (materials, the texture table, the samplers,
// the SSAO history and the HZB), so it is included once they are declared.
#include "Include/Surface.hlsli"

struct ShadingOutput
{
  float4 color : SV_TARGET0;
  float4 normal : SV_TARGET1; // view space normals for the upscaler, the same guide the forward path writes
  // Guides of the denoise step (DLSS ray reconstruction): the light the surface reflects in either
  // lobe and its shading normal with the linear roughness in the alpha channel. Written here because
  // this pass is where the material is resolved; the formats are linear, as the feature requires.
  float4 diffuseAlbedo : SV_TARGET2;
  float4 specularAlbedo : SV_TARGET3;
  float4 normalRoughness : SV_TARGET4;
};

struct ShadingInput
{
  float4 position : SV_POSITION;
  float2 uv : TEXCOORD0;
};

ShadingInput VS(uint vertexId : SV_VertexID)
{
  const float2 uv   = float2((vertexId << 1) & 2, vertexId & 2);
  const float2 clip = uv * 2.0f - 1.0f;

  ShadingInput output;
  output.position = float4(clip, 0.0f, 1.0f);
  // Screen space uv for farPlanePosition, whose y grows downwards while the clip-mapped uv grows
  // upwards: passing it straight mirrors every reconstructed ray across the middle row, and the
  // world-space lookups (sun cascades, local atlas, resampled light) sample a mirrored viewpoint -
  // detached shadows and light that read as a translucent copy of the scene (the same disease the
  // sky background had in 1664f58b).
  output.uv       = float2(uv.x, 1.0f - uv.y);
  return output;
}

// The surface the geometry pass stored, shaded with the material evaluation both paths share. The
// surface inputs come from the G-buffer, the world position is rebuilt from the depth, and everything
// downstream of that (material, lighting, shadows) runs the same code the forward pixel shader runs -
// that is what makes the two paths equal instead of merely similar.
ShadingOutput PS(ShadingInput input)
{
  const uint2 pixel = uint2(input.position.xy);
  const float depth = g_sceneDepth.Load(int3(pixel, 0));

  // Only where the geometry pass stored a surface: what the sky pass drew, and every pixel the opaque
  // passes never covered, must keep what it already holds.
  if (depth >= 1.0f)
    discard;

  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, input.uv) - cameraPosition);
  const float3 viewForward    = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);

  // The projection maps a view depth to depth = A * (1 - near / viewDepth), with A at proj[2][2] and
  // -near * A at proj[3][2] (the frame stores the camera's row major matrix transposed and the shader
  // loads it back transposed, so the projection arrives as it was built); solving that for the view
  // depth keeps the far plane out of the picture.
  const float projectionA = g_frameData.renderCamera.proj[2][2];
  const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;
  const float viewDepth   = nearPlane / max(1.0f - depth / projectionA, 1e-6f);

  const float3 positionW = cameraPosition + rayDirection * (viewDepth / max(dot(rayDirection, viewForward), 1e-3f));

  const float4 uvAndUv1        = g_gBufferUV.Load(int3(pixel, 0));
  const float4 normalAndTangent = g_gBufferNormalTangent.Load(int3(pixel, 0));
  const uint   materialAndFlags = g_gBufferMaterial.Load(int3(pixel, 0));

  SurfaceInputs surfaceInputs;
  surfaceInputs.uv            = uvAndUv1.xy;
  surfaceInputs.uv1           = uvAndUv1.zw;
  surfaceInputs.normalW       = decodeOctahedral(normalAndTangent.xy);
  surfaceInputs.tangentW      = decodeOctahedral(normalAndTangent.zw);
  surfaceInputs.tangentSign   = (materialAndFlags & (1u << 16)) ? -1.0f : 1.0f;
  surfaceInputs.isFrontFace   = ((materialAndFlags >> 17) & 1u) == 0;
  surfaceInputs.materialIndex = materialAndFlags & 0xFFFF;
  surfaceInputs.posW          = positionW;
  // KHR_materials_volume scales the thickness by the instance: transmissive materials blend over the
  // frame and stay with the forward path, so the deferred pass never needs the real scale.
  surfaceInputs.instanceScale = 1.0f;

  SurfaceData surface = loadSurface(surfaceInputs);

  ShadingOutput output;
  output.normal = packViewNormal(surface.shadingNormal, g_frameData.renderCamera.view);
  output.color  = surface.unlit ? surface.unlitColor : shadeSurface(surface, positionW, surfaceInputs.instanceScale);

  const float viewAngleCos  = saturate(dot(surface.shadingNormal, surface.viewDir));
  output.diffuseAlbedo      = float4(surface.pbr.albedo, 1.0f);
  output.specularAlbedo     = float4(calcSpecularAlbedoGuide(surface.pbr.rf0, surface.pbr.linearRoughness, viewAngleCos), 1.0f);
  output.normalRoughness    = float4(surface.shadingNormal, surface.pbr.linearRoughness);
  return output;
}
