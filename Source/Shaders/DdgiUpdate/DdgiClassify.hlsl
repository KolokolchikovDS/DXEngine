// The classification step of the DDGI update: one thread per probe reads the distances its own fixed
// rays came back with and marks the probe inactive when it sits inside geometry - or when it is so far
// from every surface that its light cannot matter. Both the blending kernels and the shading skip
// inactive probes, so this is what keeps the inside of a wall from lighting the street through it, and
// what spares a probe in the open sky the cost of being traced and blended at all.
//
// The switches have to be in this file rather than on the command line: ShaderMake hashes a --define
// into the output name, and CShaderFactory looks for the plain <name>_<entry>.dxil.
#define HLSL
#define RTXGI_COORDINATE_SYSTEM RTXGI_COORDINATE_SYSTEM_LEFT
#define CONSTS_REGISTER b0
#define CONSTS_SPACE space0
#define RAY_DATA_REGISTER u0
// This pass binds two UAVs: the ray data it reads and the probe data it writes the states into.
#define PROBE_DATA_REGISTER u1

#include "Include/DdgiShaderConfig.hlsli"

// The SDK's kernel is named DDGIProbeClassificationCS; the rename is the same one the blending shaders
// do (see DdgiClassify's sibling DdgiRelocate.hlsl).
#define DDGIProbeClassificationCS CS

#include <ddgi/ProbeClassificationCS.hlsl>
