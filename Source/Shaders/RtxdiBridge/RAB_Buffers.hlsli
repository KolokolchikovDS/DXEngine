// RAB_Buffers.hlsli — every resource the bridge reads, at the registers the host's pass descriptor
// binds them to, plus the two light buffer accessors the SDK calls by name.
//
// The G-buffer layout is the one the geometry pass and the deferred shading pass agree on: GBuffer0
// carries both texture coordinate sets, GBuffer1 the shading normal and the geometry tangent as
// octahedral pairs, GBuffer2 the material index with the per pixel flags. The previous frame's copies
// of the same three sit behind them, which is what the temporal resampling reprojects into.

#ifndef RAB_BUFFERS_HLSLI
#define RAB_BUFFERS_HLSLI

#include "RtxdiShaderParams.hlsli"

// ---- Frame constants ----

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

ConstantBuffer<RtxdiConstants> g_rtxdiConstants : register(b1);

// ---- Lights ----
// One element per light per frame copy: the local lights first, then the infinite ones (the sun), in
// the order the light buffer parameters describe. g_rtxdiLightIndexMapping translates a light index
// between consecutive frames, g_rtxdiNeighborOffsets is the SDK's table of spatial resampling offsets.

StructuredBuffer<GpuRtLightInfo> g_rtxdiLightData : register(t0);
StructuredBuffer<uint> g_rtxdiLightIndexMapping : register(t1);
StructuredBuffer<float2> g_rtxdiNeighborOffsets : register(t2);

// ---- G-buffer, current frame ----

Texture2D<float4> g_gbufferUv : register(t3);
Texture2D<float4> g_gbufferNormalTangent : register(t4);
Texture2D<uint> g_gbufferMaterial : register(t5);

// ---- G-buffer, previous frame ----

Texture2D<float4> g_prevGbufferUv : register(t6);
Texture2D<float4> g_prevGbufferNormalTangent : register(t7);
Texture2D<uint> g_prevGbufferMaterial : register(t8);

// ---- Depth and reprojection ----

Texture2D<float> g_sceneDepth : register(t9);
Texture2D<float> g_prevSceneDepth : register(t10);
Texture2D<float2> g_motionVectors : register(t11);

// ---- Scene ----

StructuredBuffer<GpuMaterialData> g_materials : register(t12);
RaytracingAccelerationStructure g_sceneTlas : register(t13);

// The instance table and the geometry the visibility ray reads when it has to alpha test what it hit:
// one element per scene instance (its material index and the mesh's byte offsets), then the shared
// vertex and index data.
StructuredBuffer<GpuRtInstanceData> g_rtInstanceData : register(t14);
ByteAddressBuffer g_rtVertices : register(t15);
ByteAddressBuffer g_rtIndices : register(t16);

// ---- Resampling outputs ----

RWStructuredBuffer<RTXDI_PackedDIReservoir> g_rtxdiReservoirs : register(u0);
RWTexture2D<float4> g_rtxdiLighting : register(u1);

// ---- Samplers ----
// The shadow comparison sampler the engine's other passes use at s4 stays unbound here: every shadow
// this pass reads is traced, not fetched from an atlas.

SamplerState g_anisotropicWrapSampler : register(s0);
SamplerState g_linearClampSampler : register(s1);
SamplerState g_pointWrapSampler : register(s2);
SamplerState g_pointClampSampler : register(s3);

// The bindless material texture table, in its own binding space as in the deferred shading pass.
Texture2D g_textures[] : register(t0, space1);

// Include/MaterialSampling.hlsli picks its sampler from the material's sampler flags - point or
// linear, clamp or wrap. This pass binds no plain linear wrap sampler: its material textures are
// fetched through the anisotropic wrap sampler at s0, and that is what the shared lookup keeps using
// for the linear wrap case, so the helper is included unchanged.
#define g_linearSampler g_anisotropicWrapSampler
#include "Include/MaterialSampling.hlsli"

// The SDK's resampling functions reach the buffers through these names: the reservoir storage and the
// spatial resampling offsets.
#define RTXDI_LIGHT_RESERVOIR_BUFFER g_rtxdiReservoirs
#define RTXDI_NEIGHBOR_OFFSETS_BUFFER g_rtxdiNeighborOffsets

// Elements of one frame copy of the light buffer. The regions the light buffer parameters describe are
// laid out inside a copy, so the end of the last region is what a copy costs: local lights, infinite
// lights, environment light - the order the host stages them in.
uint rabLightBufferElementCount()
{
  const RTXDI_LightBufferParameters bufferParams = g_rtxdiConstants.lightBufferParams;

  const uint localEnd = bufferParams.localLightBufferRegion.firstLightIndex + bufferParams.localLightBufferRegion.numLights;
  const uint infiniteEnd = bufferParams.infiniteLightBufferRegion.firstLightIndex + bufferParams.infiniteLightBufferRegion.numLights;
  const uint environmentEnd = bufferParams.environmentLightParams.lightPresent != 0 ? bufferParams.environmentLightParams.lightIndex + 1 : 0;

  return max(localEnd, max(infiniteEnd, environmentEnd));
}

// The light of a light index. The light buffer holds its frame copies back to back, so which copy an
// index refers to depends on the frame the sample was generated in: a reservoir carries the index of
// the frame that wrote it, and the resampling reads the previous frame's copy while it folds that
// sample into this frame's.
RAB_LightInfo RAB_LoadLightInfo(uint index, bool prevFrame)
{
  uint elementCount;
  uint elementStride;
  g_rtxdiLightData.GetDimensions(elementCount, elementStride);

  const uint lightCountPerFrame = max(rabLightBufferElementCount(), 1u);
  const uint frameCopyCount = max(elementCount / lightCountPerFrame, 1u);
  // The copy this frame writes is the parity of the frame index, the other one holds what the previous
  // frame left there.
  const uint frameCopy = ((g_rtxdiConstants.runtimeParams.frameIndex & 1u) ^ (prevFrame ? 1u : 0u)) % frameCopyCount;

  return g_rtxdiLightData[frameCopy * lightCountPerFrame + index];
}

// The light index a reservoir carries refers to the frame that generated it. The host keeps one map
// next to the light buffer: element i holds the index the light at i has in the other frame, offset by
// one so that a zero can mark a light that does not exist there. The returned index is negative for
// those, which is how the resampling discards a reservoir whose light is gone.
int RAB_TranslateLightIndex(uint lightIndex, bool currentToPrevious)
{
  // Both directions read the same map: consecutive frames line their light lists up index by index for
  // the lights that live through both, and the engine publishes its fixtures in a stable order.
  const uint mappedIndexPlusOne = g_rtxdiLightIndexMapping[lightIndex];
  return int(mappedIndexPlusOne) - 1;
}

#endif // RAB_BUFFERS_HLSLI
