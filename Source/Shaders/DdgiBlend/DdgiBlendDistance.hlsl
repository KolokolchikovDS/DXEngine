// The distance half of the DDGI update: the same SDK kernel as the irradiance pass, compiled for the
// distance atlas. The distances are what the shading biases its lookups by, so a volume without them
// leaks light through walls.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#define CONSTS_REGISTER b0
#define CONSTS_SPACE space0
#define RTXGI_DDGI_BLEND_RADIANCE 0
#define RTXGI_DDGI_PROBE_NUM_TEXELS 16
#define RTXGI_DDGI_PROBE_NUM_INTERIOR_TEXELS 14
#define OUTPUT_REGISTER u1
// This pass binds three UAVs: the ray data, the distance atlas it writes and the probe data.
#define PROBE_DATA_REGISTER u2

#include "Include/DdgiShaderConfig.hlsli"

// The SDK's kernel is named DDGIProbeBlendingCS; this engine's shader factory builds the file name it
// looks for from the stage's entry point, which for a compute shader is always CS (see
// getShaderEntryPoint in RenderPassBuilderUtils.cpp), so the kernel's entry is renamed to that. The
// name appears nowhere else in the SDK but its own declaration.
#define DDGIProbeBlendingCS CS

#include <ddgi/ProbeBlendingCS.hlsl>
