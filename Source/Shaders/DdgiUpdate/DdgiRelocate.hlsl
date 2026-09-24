// The relocation step of the DDGI update: one thread per probe reads the distances its own fixed rays
// came back with and moves the probe off whatever geometry it sits in - or back towards its grid
// position when nothing is near it. The offset lands in the probe data texture, and every later read of
// a probe's world position goes through it: the probe trace starts its rays there and the shading biases
// its lookups by it, so a probe that would have sampled the inside of a wall samples the street in
// front of it instead.
//
// The switches have to be in this file rather than on the command line: ShaderMake hashes a --define
// into the output name, and CShaderFactory looks for the plain <name>_<entry>.dxil.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#define CONSTS_REGISTER b0
#define CONSTS_SPACE space0
#define RAY_DATA_REGISTER u0
// This pass binds two UAVs: the ray data it reads and the probe data it writes.
#define PROBE_DATA_REGISTER u1

#include "Include/DdgiShaderConfig.hlsli"

// The SDK's kernel is named DDGIProbeRelocationCS; this engine's shader factory builds the file name it
// looks for from the stage's entry point, which for a compute shader is always CS (see
// getShaderEntryPoint in RenderPassBuilderUtils.cpp), so the kernel's entry is renamed to that. The
// name appears nowhere else in the SDK but its own declaration.
#define DDGIProbeRelocationCS CS

#include <ddgi/ProbeRelocationCS.hlsl>
