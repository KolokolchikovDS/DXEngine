// G-buffer variant of the meshlet draw: identical geometry stage, a pixel stage that stores the
// surface inputs the deferred shading pass evaluates the material from. It exists as its own shader so
// the pipelines name it (CShaderFactory looks for <name>_<entry>.dxil) instead of asking ShaderMake for
// a define-hashed variant name.
#define RT_GBUFFER
#include "MeshletDraw/MeshletDraw.hlsl"
