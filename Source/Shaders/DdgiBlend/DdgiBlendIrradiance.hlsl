// The irradiance half of the DDGI update: the rays the probe trace left in the ray data texture are
// integrated into the probe's own texels and averaged over the probe border with its neighbours. The
// kernel is the SDK's ProbeBlendingCS, compiled here for the irradiance atlas.
//
// The switches have to be in this file rather than on the command line: ShaderMake hashes a --define
// into the output name, and CShaderFactory looks for the plain <name>_<entry>.dxil.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#define CONSTS_REGISTER b0
#define CONSTS_SPACE space0
#define RTXGI_DDGI_BLEND_RADIANCE 1
#define RTXGI_DDGI_PROBE_NUM_TEXELS 8
#define RTXGI_DDGI_PROBE_NUM_INTERIOR_TEXELS 6
#define OUTPUT_REGISTER u1
// The two registers the kernel keeps beside its output: the probe data and the variability, at the
// registers of this pass's binding list (ray data, irradiance, probe data, variability).
#define PROBE_DATA_REGISTER u2
#define PROBE_VARIABILITY_REGISTER u3

#include "Include/DdgiShaderConfig.hlsli"

// The SDK's kernel is named DDGIProbeBlendingCS; this engine's shader factory builds the file name it
// looks for from the stage's entry point, which for a compute shader is always CS (see
// getShaderEntryPoint in RenderPassBuilderUtils.cpp), so the kernel's entry is renamed to that. The
// name appears nowhere else in the SDK but its own declaration.
#define DDGIProbeBlendingCS CS

#include <ddgi/ProbeBlendingCS.hlsl>
