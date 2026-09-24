#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "EngineSettings.h"

// The traced indirect light: the RTXGI volume's sampling code and the switches it wants before it is
// read. HLSL is what sends the SDK down the shader side of its host/shaders split, and the coordinate
// system has no default of its own - it #errors without one. Like everywhere else in this engine the
// switches live in the file rather than on the compiler command line: ShaderMake hashes a --define
// into its output name, and CShaderFactory looks for the plain <name>_<entry>.dxil. The sampling needs
// no root constants (the volume arrives in a buffer), so only the Switches and the sampling header are
// pulled in.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#include "Include/DdgiShaderConfig.hlsli"
#include <ddgi/Irradiance.hlsl>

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

// The probe volume of the traced indirect light, the registers the pass's resource list assigns in
// order: the packed description the volume passes publish, the two atlases the sampling reads, and the
// probe data the volume's resource struct carries (no relocation and no classification are enabled, so
// it is never sampled). The atlases sample through the linear clamp sampler below - the bilinear one
// the SDK's sampling asks for.
StructuredBuffer<DDGIVolumeDescGPUPacked> g_ddgiVolumes : register(t15);
Texture2DArray<float4> g_ddgiIrradiance : register(t16);
Texture2DArray<float4> g_ddgiDistance : register(t17);
Texture2DArray<float4> g_ddgiProbeData : register(t18);

SamplerState g_linearSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);
SamplerComparisonState g_shadowSampler : register(s4);

Texture2D g_textures[] : register(t0, space1);

// The shared surface evaluation reads the bindings above (materials, the texture table, the samplers,
// the SSAO history and the HZB), so it is included once they are declared.
#include "Include/Surface.hlsli"

// The indirect light the traced probe volume found, as the difference to the environment cube's own
// diffuse irradiance: the traced light stands in for the cube where the volume covers the surface, and
// DDGIGetVolumeBlendWeight fades the hand-over back into the cube over the volume's outermost probe.
// The difference is what the shared ambient takes (see calcEnvironmentIbl in Pbr.hlsli), so everything
// that ambient carries - the AO, the sheen layer's share, the coat's attenuation, the night factor of
// the caller - scales the traced light exactly as it scales the cube's.
//
// The frame's intensity rides in the volume description's reserved words, which the SDK never reads:
// zero there is this integration's switch, so a frame that has the volume off shades exactly as it did
// before the volume existed - no binding of its own, and no flag the host has to keep in step with the
// description the volume passes publish.
// How much of the volume's half extent the hand-over from the cube's light to the traced light is
// spread over: 0.35 leaves the inner two thirds of the volume fully traced.
static const float c_volumeInteriorFade = 0.35f;

float3 tracedDiffuseAmbient(const SurfaceData surface, float3 positionW)
{
  const DDGIVolumeDescGPUPacked packedVolume = g_ddgiVolumes[0];
  const float intensity = asfloat(packedVolume.reserved.x);
  if (intensity <= 0.0f)
    return float3(0.0f, 0.0f, 0.0f);

  const DDGIVolumeDescGPU volume = UnpackDDGIVolumeDescGPU(packedVolume);
  // The volume's own falloff only starts at its boundary, and the two sources differ there by nature:
  // the probes see what the street lets through (sky minus the buildings, plus one bounce), the cube is
  // the open sky. That difference drawn at the boundary is a ring that walks with the camera. So ramp
  // the hand-over in over the outer third of the volume as well - the traced share still reaches its
  // full value in the middle, and the change from the cube to it is spread over metres instead of one
  // probe step.
  float3 volumeOffset = positionW - (volume.origin + volume.probeScrollOffsets * volume.probeSpacing);
  volumeOffset = RTXGIQuaternionRotate(volumeOffset, RTXGIQuaternionConjugate(volume.rotation));
  const float3 halfExtent = max((volume.probeSpacing * (volume.probeCounts - 1)) * 0.5f, 1.0e-3f);
  const float3 edge       = abs(volumeOffset) / halfExtent;
  const float interior    = saturate((1.0f - max(max(edge.x, edge.y), edge.z)) / c_volumeInteriorFade);

  const float blendWeight = DDGIGetVolumeBlendWeight(positionW, volume) * (interior * interior * (3.0f - 2.0f * interior));
  if (blendWeight <= 0.0f)
    return float3(0.0f, 0.0f, 0.0f);

  DDGIVolumeResources volumeResources;
  volumeResources.probeIrradiance = g_ddgiIrradiance;
  volumeResources.probeDistance   = g_ddgiDistance;
  volumeResources.probeData       = g_ddgiProbeData;
  volumeResources.bilinearSampler = g_linearClampSampler;

  // The second argument is the direction from the camera to the surface (the SDK's cameraDirection),
  // which the engine's view direction - surface to camera - is the negative of.
  const float3 surfaceBias = DDGIGetSurfaceBias(surface.shadingNormal, -surface.viewDir, volume);

  // The SDK's estimator returns the irradiance of the hemisphere (its blending divides by the cosine
  // weights and the sampling completes the estimator with 2 PI), while the environment cube holds the
  // cosine convolution E / PI - the quantity the ambient multiplies the albedo with. Dividing the
  // traced value by PI brings it into the cube's units, so the two sources swap at equal brightness.
  const float3 tracedIrradiance =
      DDGIGetVolumeIrradiance(positionW, surfaceBias, surface.shadingNormal, volume, volumeResources) * (1.0f / 3.14159265f);

  // A cache that the probe trace's filtering passes fill can hand back a value that is not a number
  // (an out of range read in the blending kernels is undefined, and one such texel poisons the whole
  // term through the shared ambient). The term is a correction to the cube's light, so a broken lookup
  // leaves the cube's own value in place rather than taking the frame down with it.
  if (any(isnan(tracedIrradiance)) || any(isinf(tracedIrradiance)))
    return float3(0.0f, 0.0f, 0.0f);

  const float3 environmentIrradiance = sampleEnvironmentIrradiance(g_environmentIrradiance, g_linearClampSampler, surface.shadingNormal);
  return (tracedIrradiance * intensity - environmentIrradiance) * blendWeight;
}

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
  output.color  = surface.unlit ? surface.unlitColor
                                : shadeSurface(surface, positionW, surfaceInputs.instanceScale, true, tracedDiffuseAmbient(surface, positionW));

  const float viewAngleCos  = saturate(dot(surface.shadingNormal, surface.viewDir));
  output.diffuseAlbedo      = float4(surface.pbr.albedo, 1.0f);
  output.specularAlbedo     = float4(calcSpecularAlbedoGuide(surface.pbr.rf0, surface.pbr.linearRoughness, viewAngleCos), 1.0f);
  output.normalRoughness    = float4(surface.shadingNormal, surface.pbr.linearRoughness);
  return output;
}
