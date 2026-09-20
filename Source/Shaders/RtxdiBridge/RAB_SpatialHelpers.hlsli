// RAB_SpatialHelpers.hlsli — the two hooks the SDK's spatial resampling needs from the application.

#ifndef RAB_SPATIAL_HELPERS_HLSLI
#define RAB_SPATIAL_HELPERS_HLSLI

// Keeps a resampled pixel position inside the screen. The SDK draws its neighbor offsets from the
// offset table of Rtxdi/RtxdiUtils.h, so a position can land outside the viewport; clamping it puts it
// back on the nearest pixel that has a reservoir of its own.
int2 RAB_ClampSamplePositionIntoView(int2 pixelPosition, bool prevFrame)
{
  return clamp(pixelPosition, int2(0, 0), int2(g_frameData.resolution) - int2(1, 1));
}

// ReSTIR GI's check that a sample's solid angle did not change too much between the two surfaces it is
// reused across. ReSTIR DI computes no such Jacobian - its samples are analytic lights, not surfaces -
// so there is nothing to validate and nothing to clamp.
bool RAB_ValidateGISampleWithJacobian(inout float jacobian)
{
  return true;
}

#endif // RAB_SPATIAL_HELPERS_HLSLI
