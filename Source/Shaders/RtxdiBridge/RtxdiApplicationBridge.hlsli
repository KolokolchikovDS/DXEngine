// RtxdiApplicationBridge.hlsli — the bridge between the RTXDI resampling functions and the engine.
//
// The SDK brings the resampling logic; the bridge brings everything it cannot know about the
// application: the material evaluation, the light sampling of the engine's light buffer, the ray
// tracing and the G-buffer. The two meet over the RAB_ prefixed functions, whose structures are opaque
// to the SDK.
//
// The layout follows the SDK's own minimal sample - one header per concern, pulled in dependency
// order - with the addition of RtxdiShaderParams.hlsli, which holds the app side parameter block and
// the engine constants the rest of the bridge derives from it. Presampling is off for this
// integration (RtxdiShaderParams.hlsli defines it), so the headers that only exist for the
// presampling, ReGIR and path tracer passes are not part of this bridge: no RAB_MISCallbacks.hlsli
// (its NEE MIS weights are a path tracer concept) and no RIS buffer accessors.
//
// The includer has to have declared nothing: RAB_Buffers.hlsli declares the resources the bridge reads
// at the registers the host's pass descriptor binds them to.

#ifndef RTXDI_APPLICATION_BRIDGE_HLSLI
#define RTXDI_APPLICATION_BRIDGE_HLSLI

#include "RtxdiShaderParams.hlsli"
#include "RAB_Buffers.hlsli"
#include "RAB_RayPayload.hlsli"
#include "RAB_RTShaders.hlsli"
#include "RAB_Material.hlsli"
#include "RAB_LightSample.hlsli"
#include "RAB_Surface.hlsli"
#include "RAB_LightInfo.hlsli"
#include "RAB_LightSampling.hlsli"
#include "RAB_VisibilityTest.hlsli"
#include "RAB_SpatialHelpers.hlsli"
#include "RAB_NeighborSelection.hlsli"

#endif // RTXDI_APPLICATION_BRIDGE_HLSLI
