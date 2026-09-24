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
// The traced specular reflections, at half the render size: sampled where the frame's own pass has a
// sample for the pixel (the alpha says whether it does).
Texture2D<float4> g_rtReflection : register(t19);
// The traced ambient occlusion, at half the render size: the share of a pair of short rays that found
// nothing, one means unoccluded (see the RtAO pass).
Texture2D<float> g_rtAO : register(t20);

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
// Words of the volume description's reserved section, which the SDK never reads, carry this
// integration's own state: x is the frame's intensity - zero is the switch that silences the term, so a
// frame that has the volume off shades exactly as it did before the volume existed - and y says whether
// the atlases have been filled. The volume fills on a schedule rather than once a frame, so without
// that second word the shading would read whatever the textures held before the first fill.
//
// The hand-over back into the cube is the SDK's own blend weight and nothing else: the volume is fitted
// to the scene, so the boundary it fades over lies outside the playable area. The ramp this integration
// used to spread over the volume's interior was hiding a boundary that walked with the camera, and it
// made the share of traced light a surface receives depend on where that surface sits in the volume.
// The traced reflection, as the difference to the specular the environment cube would give over the
// same weight. The shading adds what this returns to the colour it shaded, so where the traced sample
// and the cube agree the swap costs nothing, and where the pass wrote nothing (its alpha is zero: the
// surface is too rough for a single ray, or the pass is off) the difference is zero as well.
// The occlusion the ambient takes: the traced one where the ray traced path has produced it, the
// screen space estimate otherwise. Half resolution, so the sample is a straight bilinear tap - the two
// rays a texel carries are already an average, and the pass's own dither keeps the residual noise fine
// enough that the tap's footprint flattens it rather than smearing it.
// The traced ambient occlusion, at half the render size: the share of a pair of short rays per texel
// that found nothing, one meaning unoccluded. Sampled bilinearly, so the two by two block the pass
// traced with covers the four pixels that read it.
float rtAmbientOcclusion(float2 screenUv, float centreViewDepth)
{
  if (g_frameData.rtAOEnabled == 0)
    return 1.0f;

  // Six rays on a half resolution texel are still grain, and the term multiplies the ambient, so what
  // the eye reads as noise here is noise over the whole indirect light. A three by three gather flattens
  // it - but it has to stop at a depth discontinuity: the texels of a neighbouring surface carry that
  // surface's occlusion, and mixing them in is what paints dark blotches on a flat wall next to
  // anything standing close to it.
  uint2 aoSize;
  g_rtAO.GetDimensions(aoSize.x, aoSize.y);
  const float2 aoTexel = 1.0f / float2(aoSize);

  uint2 depthSize;
  g_sceneDepth.GetDimensions(depthSize.x, depthSize.y);

  const float projectionA = g_frameData.renderCamera.proj[2][2];
  const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;

  float traced = 0.0f;
  float weight = 0.0f;
  for (int dy = -1; dy <= 1; ++dy)
  {
    for (int dx = -1; dx <= 1; ++dx)
    {
      const float2 offsetUv  = screenUv + float2(dx, dy) * aoTexel;
      const float  tapDepth  = g_sceneDepth.Load(int3(int2(offsetUv * float2(depthSize)), 0));
      const float  tapView   = nearPlane / max(1.0f - tapDepth / projectionA, 1.0e-6f);
      const float  tapWeight = saturate(1.0f - abs(tapView - centreViewDepth) / (0.25f * centreViewDepth));
      traced += g_rtAO.SampleLevel(g_linearClampSampler, offsetUv, 0.0f) * tapWeight;
      weight += tapWeight;
    }
  }
  traced = weight > 0.0f ? traced / weight : 1.0f;

  return lerp(1.0f, traced, RT_AO_WEIGHT);
}

float4 tracedSpecularAmbient(const SurfaceData surface, float2 screenUv)
{
  if (g_frameData.rtReflectionsEnabled == 0)
    return float4(0.0f, 0.0f, 0.0f, 0.0f);

  const float4 traced = g_rtReflection.SampleLevel(g_linearClampSampler, screenUv, 0.0f);
  if (traced.a <= 0.0f)
    return float4(0.0f, 0.0f, 0.0f, 0.0f);

  // The same split sum term and the same environment intensity the cube's specular is scaled by, and a
  // weight that lets go of the traced sample as the surface roughens.
  const float  viewAngleCos = saturate(dot(surface.shadingNormal, surface.viewDir));
  const float3 envBrdf      = evaluateEnvironmentSplitSum(surface.pbr.rf0, viewAngleCos, surface.pbr.linearRoughness);
  const float  weight       = RT_REFLECTION_WEIGHT * saturate(1.0f - surface.pbr.linearRoughness / RT_REFLECTION_ROUGHNESS_MAX);

  // The sample the traced value stands in for: the cube at the same roughness, but never its sharpest
  // level. That level is the one the bake composites the sun's disk into - a disk a fraction of a cube
  // texel wide, which a half resolution ray cannot reproduce - and the ambient the shading already
  // added keeps it there. Comparing against it would subtract a sun the traced sample never had, and
  // the disk would go out on every mirror.
  const float3 reflectDir = reflect(-surface.viewDir, surface.shadingNormal);
  const float  referenceMip = max(saturate(surface.pbr.linearRoughness) * float(ENVIRONMENT_CUBE_MIPS - 1), 1.0f);
  const float3 cubeSpecular = g_environmentRadiance.SampleLevel(g_linearClampSampler, reflectDir, referenceMip).rgb
      * ENVIRONMENT_SPECULAR_INTENSITY;

  // The alpha stays zero: the term carries no coverage of its own.
  return float4((traced.rgb - cubeSpecular) * envBrdf * weight, 0.0f);
}

float3 tracedDiffuseAmbient(const SurfaceData surface, float3 positionW)
{
  const DDGIVolumeDescGPUPacked packedVolume = g_ddgiVolumes[0];
  const float intensity = asfloat(packedVolume.reserved.x);
  const float filled    = asfloat(packedVolume.reserved.y);
  if (intensity <= 0.0f || filled <= 0.0f)
    return float3(0.0f, 0.0f, 0.0f);

  const DDGIVolumeDescGPU volume = UnpackDDGIVolumeDescGPU(packedVolume);
  // One over the volume's interior, fading to zero across its outermost probe.
  const float blendWeight = DDGIGetVolumeBlendWeight(positionW, volume);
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
  // The ambient this surface gathers is scaled by what reaches it: the traced occlusion where the ray
  // traced path produced one, and the surface's own map the way the raster paths read it otherwise.
  // The traced indirect is a separate argument to the shading, not something the surface's own map
  // reaches, so it is scaled here too - in a scene lit mostly by the probe volume, that term is most
  // of what the occlusion is supposed to act on, and scaling the map alone leaves it untouched.
  const float tracedOcclusion = rtAmbientOcclusion(input.uv, viewDepth);
  surface.ao *= tracedOcclusion;

  output.color  = surface.unlit ? surface.unlitColor
                                : shadeSurface(surface, positionW, surfaceInputs.instanceScale, true,
                                               tracedDiffuseAmbient(surface, positionW) * tracedOcclusion)
                                      + tracedSpecularAmbient(surface, input.uv);

  const float viewAngleCos  = saturate(dot(surface.shadingNormal, surface.viewDir));
  output.diffuseAlbedo      = float4(surface.pbr.albedo, 1.0f);
  output.specularAlbedo     = float4(calcSpecularAlbedoGuide(surface.pbr.rf0, surface.pbr.linearRoughness, viewAngleCos), 1.0f);
  output.normalRoughness    = float4(surface.shadingNormal, surface.pbr.linearRoughness);
  return output;
}
