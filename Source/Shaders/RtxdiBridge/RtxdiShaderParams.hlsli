// RtxdiShaderParams.hlsli — the parameter block of the RTXDI resampling passes, plus the engine
// constants the rest of the bridge derives from it.
//
// The host fills one RtxdiConstants per frame out of the SDK's ReSTIRDI context, and the parameter
// structs themselves come from Rtxdi/DI/ReSTIRDIParameters.h, so the shader side cannot drift from
// the context that produced them.

#ifndef RTXDI_SHADER_PARAMS_HLSLI
#define RTXDI_SHADER_PARAMS_HLSLI

#include "SharedRenderTypes.h"
#include "SharedConstants.h"

// This integration samples its first light in the same dispatch that resamples it (see RtDi.hlsl):
// there is no RIS buffer, no light presampling pass and no ReGIR grid, so the SDK code that needs
// them stays out of the compiled shader. The define has to be seen by every Rtxdi header, which is
// why it lives here rather than in the shader.
#ifndef RTXDI_ENABLE_PRESAMPLING
#define RTXDI_ENABLE_PRESAMPLING 0
#endif

// One 8x8 group per screen tile, the size the SDK's fused kernels use.
#define RTXDI_SCREEN_SPACE_GROUP_SIZE 8

// The depth buffer holds 1 wherever the geometry pass stored nothing — the sky the background pass
// drew, and every pixel no opaque pass covered. That is the engine's own test for "no surface here"
// (DeferredShading.ps and RtShadow.cs both branch on it), so the bridge keeps the convention and
// marks the surface it hands to the SDK with the far plane as its linear view depth.
#define BACKGROUND_DEPTH CAMERA_Z_FAR

// A visibility ray stops this far short of its light sample: the sample sits on the surface of the
// light, and a ray ending exactly there would be decided by the tessellation of a surface that is not
// part of the scene.
#define RTXDI_VISIBILITY_RAY_BIAS 0.01f

#include "Rtxdi/DI/ReSTIRDIParameters.h"

// The light of the light buffer, in the engine's own form: the RTXDI code treats it as opaque and only
// the bridge functions look inside it (see RAB_LightInfo.hlsli and RAB_LightSampling.hlsli).
typedef GpuRtLightInfo RAB_LightInfo;

// The per frame constants of the resampling passes, in the order the host fills them. Every member is
// a 4-byte scalar or a group of them filling whole 16-byte rows, so the HLSL constant buffer layout is
// the C++ one: 192 bytes, no padding between the members, and a copy of the C++ struct maps onto the
// buffer exactly as it stands.
//
// What the host side has to keep in mind about this block and the light buffer it describes:
//   - The light buffer holds two frame copies back to back, each one as long as the light buffer
//     regions say: the local lights, then the infinite ones, then the environment light (which closes
//     the copy). RAB_LoadLightInfo resolves an index to the copy the sampling frame wrote - the parity
//     of runtimeParams.frameIndex for this frame, the other one for prevFrame - so the host has to
//     stage both copies, or leave the buffer at one copy's length to make the parity a no-op.
//   - The index map at t1: entry i must hold the index the light at i has in the other frame, offset
//     by one, and zero for a light that does not exist there.
//   - initialSamplingParams: numEnvironmentSamples and numBrdfSamples have to stay zero. The sky is
//     not in the light buffer and the engine's lights are analytic, so neither stream can produce a
//     sample; their counts only scale down the MIS weight of the local light stream (the SDK's
//     defaults would leave it at 0.8, making the local lights 25% brighter than the sun's stream).
//   - numInfiniteLightSamples is the sun's stream and does not enter the MIS weights above.
//   - The local lights are sampled as the spheres around their positions (the radius in
//     positionAndRadius), so their staged radiance in colorAndPower.rgb scales the direct lighting by
//     the sphere's solid angle: a fixture of radius 0.05 m contributes about a 127th of what the
//     engine's own 1 / (1 + d^2) model would for the same colour and intensity.
struct RtxdiConstants
{
  RTXDI_RuntimeParameters runtimeParams;
  RTXDI_LightBufferParameters lightBufferParams;
  RTXDI_ReservoirBufferParameters restirDIReservoirBufferParams;
  RTXDI_DIInitialSamplingParameters initialSamplingParams;
  RTXDI_DISpatioTemporalResamplingParameters spatioTemporalResamplingParams;
  uint enableResampling;
  uint inputBufferIndex;
  uint outputBufferIndex;
  uint pad;
};

#endif // RTXDI_SHADER_PARAMS_HLSLI
