// The switches the RTXGI DDGI kernels expect before they are included, in one place.
//
// The SDK demands every one of them at compile time and #errors without them. They cannot come from the
// ShaderMake command line: ShaderMake hashes a --define into the output name, and CShaderFactory looks
// for the plain <name>_<entry>.dxil. The per pass switches (which atlas a blending dispatch writes, its
// texel resolution, its register) stay in the shader that compiles it and win over the defaults here.
//
// Nothing in this SDK is bindless in this integration and nothing is reflected: the passes bind every
// resource by hand, in the register order this file fixes.

#ifndef DDGI_SHADER_CONFIG_HLSLI
#define DDGI_SHADER_CONFIG_HLSLI

#include "SharedRenderTypes.h"
#include "EngineSettings.h"

#if !defined(RTXGI_DDGI_RESOURCE_MANAGEMENT)
#define RTXGI_DDGI_RESOURCE_MANAGEMENT 0
#endif

#if !defined(RTXGI_DDGI_SHADER_REFLECTION)
#define RTXGI_DDGI_SHADER_REFLECTION 0
#endif

#if !defined(RTXGI_DDGI_BINDLESS_RESOURCES)
#define RTXGI_DDGI_BINDLESS_RESOURCES 0
#endif

// Probe blending runs one thread per texel of a probe and reads the probe's rays; the shared memory
// path couples the two and the SDK's own example size is a busy loop away from the ray count this
// integration traces. Off is the simple, correct one.
#if !defined(RTXGI_DDGI_BLEND_SHARED_MEMORY)
#define RTXGI_DDGI_BLEND_SHARED_MEMORY 0
#endif

#if !defined(RTXGI_DDGI_BLEND_SCROLL_SHARED_MEMORY)
#define RTXGI_DDGI_BLEND_SCROLL_SHARED_MEMORY 0
#endif

// The volumes do not scroll: their origin moves in whole probe steps and every probe is re-traced, so
// no atlas plane is ever reused for different probes.
#if !defined(RTXGI_DDGI_USE_SHADER_CONFIG_FILE)
#define RTXGI_DDGI_USE_SHADER_CONFIG_FILE 0
#endif

#if !defined(VOLUME_CONSTS_REGISTER)
#define VOLUME_CONSTS_REGISTER t0
#endif
#if !defined(VOLUME_CONSTS_SPACE)
#define VOLUME_CONSTS_SPACE space0
#endif

#if !defined(RAY_DATA_REGISTER)
#define RAY_DATA_REGISTER u0
#endif
#if !defined(RAY_DATA_SPACE)
#define RAY_DATA_SPACE space0
#endif

#if !defined(OUTPUT_SPACE)
#define OUTPUT_SPACE space0
#endif

#if !defined(PROBE_DATA_REGISTER)
#define PROBE_DATA_REGISTER u3
#endif
#if !defined(PROBE_DATA_SPACE)
#define PROBE_DATA_SPACE space0
#endif

#if !defined(PROBE_VARIABILITY_REGISTER)
#define PROBE_VARIABILITY_REGISTER u4
#endif
#if !defined(PROBE_VARIABILITY_SPACE)
#define PROBE_VARIABILITY_SPACE space0
#endif

// Both only paint a debugging pattern into the atlas instead of the light.
#if !defined(RTXGI_DDGI_DEBUG_PROBE_INDEXING)
#define RTXGI_DDGI_DEBUG_PROBE_INDEXING 0
#endif
#if !defined(RTXGI_DDGI_DEBUG_OCTAHEDRAL_INDEXING)
#define RTXGI_DDGI_DEBUG_OCTAHEDRAL_INDEXING 0
#endif

#endif
