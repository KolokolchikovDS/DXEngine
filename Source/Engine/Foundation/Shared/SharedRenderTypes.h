#pragma once

#include "SharedConstants.h"
#include "EngineSettings.h"

#ifdef __cplusplus
#include "Math/Vector.h"
#include "Math/Matrix.h"
#include <cstdint>
#define FLOAT2 math::CVector<float, 2>
#define FLOAT3 math::CVector<float, 3>
#define FLOAT4 math::CVector<float, 4>
#define FLOAT4X4 math::CMatrix
#define UINT32 std::uint32_t
#define UINT16 std::uint16_t
#define INT16 std::int16_t
#define FLOAT16 std::uint16_t
#define ALIGNAS16 alignas(16)
#define ALIGNAS256 alignas(256)
#else
#define FLOAT2 float2
#define FLOAT3 float3
#define FLOAT4 float4
#define FLOAT4X4 float4x4
#define UINT32 uint
#define UINT16 uint16_t
#define INT16 int16_t
#define FLOAT16 float16_t
#define ALIGNAS16
#define ALIGNAS256
#endif


struct DebugLineRenderItem
{
  FLOAT3 start;
  float thickness;
  FLOAT3 end;
  UINT32 color;
};

struct DebugLinesCount
{
  UINT32 value;
  float padding[3];
};

struct TextGroupMapping
{
  UINT32 characterQueueIndex;
  UINT32 glyphletIndex;
};

enum
{
  FRUSTUM_PLANE_LEFT = 0,
  FRUSTUM_PLANE_RIGHT = 1,
  FRUSTUM_PLANE_TOP = 2,
  FRUSTUM_PLANE_BOTTOM = 3,
  FRUSTUM_PLANE_NEAR = 4,
  FRUSTUM_PLANE_FAR = 5,
};

struct FrustumPlane
{
  FLOAT3 normal;
  float padding;
  FLOAT3 position;
  float padding1;
};

struct FrustumCone
{
  FLOAT3 tip;
  float height;
  FLOAT3 direction;
  float angle;
};

struct FrustumData
{
  FrustumPlane planes[6];
  FrustumCone cone;
  FLOAT4 sphere;
  FLOAT4 corners[8];
};

struct CameraData
{
  FLOAT4X4 view;
  FLOAT4X4 proj;
  FLOAT4X4 viewProj;
  FrustumData frustum;
};

enum
{
  LIGHT_TYPE_DIRECTIONAL = 0,
  LIGHT_TYPE_POINT = 1,
  LIGHT_TYPE_SPOT = 2,
};

enum
{
  RENDER_MODE_LIT = 1, // day: sun only, local lights off
  RENDER_MODE_NIGHT = 2, // night: local lights only, sun off
  RENDER_MODE_MESHLET_COLOR = 3,
  RENDER_MODE_WIREFRAME = 4,
  RENDER_MODE_NORMALS = 5,
  RENDER_MODE_HZB_DEBUG = 9, // composite presents the HZB instead of the scene
  RENDER_MODE_MOTION_VECTORS = 10, // tonemap presents the motion vector buffer instead of the scene
  RENDER_MODE_SSAO = 11, // tonemap presents the SSAO history instead of the scene
  RENDER_MODE_NORMALS_RT = 12, // tonemap presents the normal render target instead of the scene
  RENDER_MODE_RT_DEBUG = 13, // tonemap presents what the ray traced debug view found
  // G-buffer debug views: the geometry pass stores the surface inputs the deferred shading pass
  // evaluates the material from, the resolve pass presents them. The three are contiguous so both the
  // CPU and the shaders can test for the group with a range check.
  RENDER_MODE_GBUFFER_NORMAL = 14,   // world normal and tangent (octahedral halves)
  RENDER_MODE_GBUFFER_UV = 15,       // the two texture coordinate sets
  RENDER_MODE_GBUFFER_MATERIAL = 16, // material index with the per pixel flags
  RENDER_MODE_RTDI = 17, // tonemap presents the resampled direct lighting texels as they are, with no projection
};

// 4 x float4: 64 bytes with 16-byte aligned members, so cbuffer array stride is deterministic
struct LightData
{
  FLOAT4 positionAndRange;      // xyz = position, w = range
  FLOAT4 directionAndIntensity; // xyz = direction, w = intensity
  FLOAT4 colorAndAngles;        // rgb = color, w = innerConeAngle
  FLOAT4 typeAndAngles;         // x = outerConeAngle, y = type
};

struct SunData
{
  FLOAT4 directionAndIntensity; // xyz = direction the light travels, w = intensity
  FLOAT4 colorAndPadding;       // xyz = color
};

// One CSM cascade: ortho box fitted to its view slice, texel-snapped.
struct SunCascadeData
{
  FLOAT4X4 viewProj;  // light clip space (same row-major-transposed convention as CameraData)
  FLOAT4 atlasRect;   // xy = uv offset, zw = uv scale of the cascade tile
  float splitFar;     // view-space far plane of this cascade (linear depth select)
  float bias;         // constant depth bias (texel-scaled + shadow LOD error)
  float texelSize;    // atlas uv texel, for the PCF kernel
  float texelWorld;   // world units per atlas texel, for the normal bias
};

enum
{
  LOCAL_SHADOW_FACE_SPOT = 0,  // single perspective face
  LOCAL_SHADOW_FACE_POINT = 1, // dual-paraboloid (front/back hemispheres in world axes)
};

// One shadow-casting local light in the atlas (see LocalShadowPass).
struct LocalShadowCaster
{
  FLOAT4X4 viewProj;   // spot sampling/render VP (transposed); unused for points
  FLOAT4 lightPos;     // xyz = light position, w = invFar (1 / shadow far plane)
  FLOAT4 atlasRect[2]; // per-face uv rect: xy = offset, zw = scale (spot: [0]; point: [0] = front, [1] = back)
  FLOAT4 params;       // x = face kind, y = bias, z = owning LightData index, w = unused
};

enum
{
  CULL_FLAG_CPU = 1 << 0,
  CULL_FLAG_GPU_INSTANCE = 1 << 1,
  CULL_FLAG_GPU_MESHLET = 1 << 2,
  CULL_FLAG_GPU_OCCLUSION_HZB = 1 << 3,
  CULL_FLAG_GPU_STATS = 1 << 4,
  CULL_FLAG_CULLING_PREVIEW = 1 << 5,
};

struct FrameData
{
  CameraData camera;
  FLOAT2 resolution;
  float padding0;
  float padding1;
  FLOAT4 cameraPosition;
  UINT32 lightCount;
  UINT32 renderMode;
  UINT32 maxVisibleMeshlets;
  UINT32 cullingFlags;
  FLOAT2 hzbResolution;
  UINT32 hzbLevelCount;
  UINT32 padding2;
  SunData sun;
  LightData lights[MAX_LIGHTS];
  CameraData renderCamera;
  FLOAT4 renderCameraPosition;
  FLOAT4X4 prevRenderViewProj; // previous frame render view-projection (without jitter), for motion vectors
  FLOAT2 jitterOffset; // current frame subpixel jitter in pixels, applied to the render projection
  FLOAT2 padding3;
  UINT32 upscalerEnabled; // 1 while a temporal upscaler owns the final color (tonemap reads its output)
  UINT32 rtShadowsEnabled; // 0 = sun shadows come from the cascades, 1 = from the ray traced shadow pass
  UINT32 rtDiEnabled;      // 0 = the shading lights the scene itself, 1 = it reads the resampled direct light
  UINT32 paddingOutputResolution; // keeps the float2 below off a 16 byte row boundary: HLSL pushes a
                                  // variable that would straddle one into the next row, which shifts
                                  // every field after it by four bytes against the host layout
  FLOAT2 outputResolution; // display (post-upscale) resolution
  UINT32 rtReflectionsEnabled; // 0 = the specular ambient is the environment cube's alone
  UINT32 rtAOEnabled; // 0 = the ambient's occlusion is the screen space estimate's alone
  SunCascadeData sunCascades[SUN_CASCADE_COUNT];
  UINT32 sunCascadeCount;
  float shadowDistance; // view-space range covered by cascades; beyond it sun is unshadowed
  // NOTE: no scalar arrays (float[N]/uint[N]) in constant-buffer structs! HLSL
  // strides every cbuffer array element to 16 bytes while C++ packs tightly,
  // silently shifting all following fields. Use explicit scalar paddings.
  // Cloud shadow map: the world square it covers, in meters, on the ground plane (y = 0).
  float cloudShadowCenterX;
  float cloudShadowCenterZ;
  // Reverse lookup (light -> caster) is a short uniform loop over casters in
  // the pixel shader: a scalar index array would pack differently in HLSL.
  LocalShadowCaster localShadowCasters[MAX_LOCAL_SHADOW_CASTERS];
  UINT32 localShadowCasterCount;
  UINT32 ssaoEnabled; // 0 = skip SSAO sampling (history goes stale but unused)
  float cloudShadowExtent; // side of the cloud shadow map's square, in meters
  UINT32 cloudShadowsEnabled; // 0 = the sun ignores what the cloud layer takes out of it
};

// Layout guard: HLSL strides every cbuffer array element to 16 bytes while C++
// packs tightly, so scalar arrays are banned above (explicit scalar paddings).
// DXC 1.8 has neither working static_assert nor constant sizeof on structs, so
// cross-language size parity is enforced by C++ asserts in RenderResourceManager.cpp.
#ifdef __cplusplus
static_assert(sizeof(FrameData) == 6624, "FrameData must stay 6624 bytes to match the HLSL cbuffer size");
static_assert(sizeof(LightData) == 64, "LightData must stay 64 bytes to match the HLSL cbuffer array stride");
static_assert(sizeof(SunCascadeData) == 96, "SunCascadeData must stay 96 bytes to match the HLSL cbuffer layout");
static_assert(sizeof(LocalShadowCaster) == 128, "LocalShadowCaster must stay 128 bytes to match the HLSL cbuffer layout");
#endif

struct PerInstanceData
{
  int perInstanceOffset;
  float padding[3];
};

struct InstanceTransform
{
  FLOAT3 position;
  UINT16 batchIndex;
  UINT16 scaleX;
  UINT16 scaleY;
  UINT16 scaleZ;
  INT16 rotX;
  INT16 rotY;
  INT16 rotZ;
  INT16 padding;
};

struct InstanceMatrices
{
  FLOAT4X4 world;
  FLOAT4X4 mvp;
};

struct RawVertex
{
  FLOAT16 x;
  FLOAT16 y;
  FLOAT16 z;
  UINT16 tangent; // 8-8 octahedral
  UINT32 normal; // 10-10-10-2
  FLOAT16 tu;
  FLOAT16 tv;
  FLOAT16 tu1;
  FLOAT16 tv1;
};

struct VertexPosition
{
  FLOAT16 x;
  FLOAT16 y;
  FLOAT16 z;
  UINT16 padd;
};

struct VertexAttribute
{
  UINT32 normal; // 10-10-10-2
  FLOAT16 tu;
  FLOAT16 tv;
  UINT16 tangent; // 8-8 octahedral
  UINT16 padd;
  FLOAT16 tu1;
  FLOAT16 tv1;
  float padding;
};

struct Meshlet
{
  UINT32 vertexOffset;
  UINT32 triangleOffset;
  UINT32 vertexCount;
  UINT32 triangleCount;
};

struct InstancedBatch
{
  UINT32 lodsOffset;
  UINT32 lodsCount;
  UINT32 instanceOffset;
  UINT32 instanceCount;
  UINT32 materialIndex;
  UINT32 maxMeshletCount;
  FLOAT4 meshBounds;
  UINT32 shadowLodOffset; // single bounded-error LOD for the shadow wave
  UINT32 shadowLodCount;
};

struct MeshLod
{
  UINT32 meshletOffset;
  UINT32 meshletCount;
  float error;
  float padding;
};

struct MeshletBounds
{
  FLOAT4 sphere;
  // Tight local-space vertex bounds for the HZB occlusion test (projected as a box,
  // unlike the conservative sphere above). Zero-filled when unavailable; the shader
  // falls back to keeping the meshlet visible for degenerate boxes.
  FLOAT3 aabbMin;
  float padding0;
  FLOAT3 aabbMax;
  float padding1;
};

struct DispatchIndirectArgs
{
  UINT32 threadGroupCountX;
  UINT32 threadGroupCountY;
  UINT32 threadGroupCountZ;
};

struct MeshletCandidate
{
  UINT32 instanceIdx;
  UINT32 globalMeshletIdx;
  UINT32 vertexOffset;
  UINT32 triangleOffset;
  UINT32 packedCounts;
  UINT32 materialIndex;
  UINT32 sourceInstanceIdx;
  UINT32 padding;
};

struct MeshletRenderItem
{
  UINT32 instanceIdx;
  UINT32 vertexOffset;
  UINT32 triangleOffset;
  UINT32 packedCounts;
  UINT32 materialIndex;
};

enum
{
  MATERIAL_FLAG_HAS_BASE_COLOR = 1 << 0,
  MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS = 1 << 1,
  MATERIAL_FLAG_HAS_NORMAL = 1 << 2,
  MATERIAL_FLAG_HAS_OCCLUSION = 1 << 3,
  MATERIAL_FLAG_HAS_EMISSIVE = 1 << 4,
  MATERIAL_FLAG_ALPHA_MASK = 1 << 5,
  MATERIAL_FLAG_TRANSPARENT = 1 << 6,
  MATERIAL_FLAG_SPEC_GLOSS = 1 << 7,
  MATERIAL_FLAG_DOUBLE_SIDED = 1 << 8,
  MATERIAL_FLAG_UNLIT = 1 << 9,
  MATERIAL_FLAG_SAMPLER_POINT = 1 << 10,
  MATERIAL_FLAG_SAMPLER_CLAMP = 1 << 11,
  MATERIAL_FLAG_HAS_SPECULAR = 1 << 12,
  MATERIAL_FLAG_HAS_SPECULAR_COLOR = 1 << 13,
  MATERIAL_FLAG_HAS_TRANSMISSION = 1 << 14,
  MATERIAL_FLAG_HAS_THICKNESS = 1 << 15,
  // Transmissive (KHR_materials_transmission), but not alpha blended: the material has to be drawn
  // after the opaque geometry to read what is behind it, so the culling routes it to the
  // transparent list while its alpha stays 1.
  MATERIAL_FLAG_TRANSMISSIVE = 1 << 16,
  MATERIAL_FLAG_HAS_CLEARCOAT = 1 << 17,
  MATERIAL_FLAG_HAS_CLEARCOAT_ROUGHNESS = 1 << 18,
  MATERIAL_FLAG_HAS_CLEARCOAT_NORMAL = 1 << 19,
  MATERIAL_FLAG_HAS_SHEEN_COLOR = 1 << 20,
  MATERIAL_FLAG_HAS_SHEEN_ROUGHNESS = 1 << 21,
  MATERIAL_FLAG_HAS_ANISOTROPY = 1 << 22,
};

// Which half of the visible meshlet list a draw pass consumes: the rasterizer backface cull
// needs two-sided materials in a cull-free pipeline, so the list is drawn once per class.
enum
{
  MATERIAL_CLASS_SINGLE_SIDED = 0,
  MATERIAL_CLASS_DOUBLE_SIDED = 1,
  MATERIAL_CLASS_ALL = 2,
};

// Per-texture UV mapping from glTF: effective texCoord channel plus the
// KHR_texture_transform (offset/scale/rotation, spec order: offset + R * S * uv).
struct GpuUvTransform
{
  FLOAT2 offset;
  FLOAT2 scale;
  float rotation;
  UINT32 texCoord;
};

struct GpuMaterialData
{
  UINT32 baseColorTextureIndex;
  UINT32 metallicRoughnessTextureIndex;
  UINT32 normalTextureIndex;
  UINT32 occlusionTextureIndex;
  UINT32 emissiveTextureIndex;
  UINT32 specularTextureIndex;     // KHR_materials_specular strength, alpha channel
  UINT32 specularColorTextureIndex; // KHR_materials_specular F0 color, sRGB
  UINT32 transmissionTextureIndex; // KHR_materials_transmission factor, red channel
  UINT32 thicknessTextureIndex;    // KHR_materials_volume thickness, green channel
  UINT32 clearcoatTextureIndex;          // KHR_materials_clearcoat intensity, red channel
  UINT32 clearcoatRoughnessTextureIndex; // KHR_materials_clearcoat roughness, green channel
  UINT32 clearcoatNormalTextureIndex;    // KHR_materials_clearcoat normal map
  UINT32 sheenColorTextureIndex;     // KHR_materials_sheen colour, rgb, sRGB
  UINT32 sheenRoughnessTextureIndex; // KHR_materials_sheen roughness, alpha channel
  UINT32 anisotropyTextureIndex;     // KHR_materials_anisotropy direction (rg) and strength (b)
  UINT32 flags;
  UINT32 padding0;
  UINT32 padding1;
  UINT32 padding2;
  UINT32 padding3;
  UINT32 padding4;
  UINT32 padding5;
  UINT32 padding6;
  UINT32 padding7;
  FLOAT4 baseColorFactor;
  FLOAT4 emissiveFactor;
  FLOAT2 metallicRoughnessFactor;
  float alphaCutoff;
  float normalScale;
  float occlusionStrength;
  float emissiveStrength;
  float transmissionFactor;  // KHR_materials_transmission
  float thicknessFactor;     // KHR_materials_volume, 0 = thin-walled
  FLOAT4 attenuationParams;  // rgb = attenuationColor, w = attenuationDistance (KHR_materials_volume)
  FLOAT4 specularColorFactor; // rgb = specular color, w = specular factor (KHR_materials_specular)
  float ior; // index of refraction (KHR_materials_ior), drives the dielectric F0
  float clearcoatFactor;          // KHR_materials_clearcoat, scales the coat layer
  float clearcoatRoughnessFactor; // KHR_materials_clearcoat
  float clearcoatNormalScale;     // KHR_materials_clearcoat normal map scale
  FLOAT4 sheenFactors; // rgb = sheenColorFactor, w = sheenRoughnessFactor (KHR_materials_sheen)
  FLOAT4 anisotropyParams; // x = anisotropyStrength, y = anisotropyRotation (KHR_materials_anisotropy)
  GpuUvTransform baseColorTransform;
  GpuUvTransform metallicRoughnessTransform;
  GpuUvTransform normalTransform;
  GpuUvTransform occlusionTransform;
  GpuUvTransform emissiveTransform;
  GpuUvTransform specularTransform;
  GpuUvTransform specularColorTransform;
  GpuUvTransform transmissionTransform;
  GpuUvTransform thicknessTransform;
  GpuUvTransform clearcoatTransform;
  GpuUvTransform clearcoatRoughnessTransform;
  GpuUvTransform clearcoatNormalTransform;
  GpuUvTransform sheenColorTransform;
  GpuUvTransform sheenRoughnessTransform;
  GpuUvTransform anisotropyTransform;
};

// One entry per ray tracing instance, indexed by the instance id the top level structure carries (the
// render batch index): the material of its geometry and where that geometry's triangles sit in the
// shared ray tracing vertex and index buffers (both in bytes, as the build addresses them). The shadow
// pass reads it to alpha test what one of its rays hit.
struct GpuRtInstanceData
{
  UINT32 materialIndex;
  UINT32 vertexOffsetBytes;
  UINT32 indexOffsetBytes;
  UINT32 padding;
};

// The polymorphic light types the RTXDI light buffer carries: the resampling passes sample a light by
// its index and branch on this type. The sky does not enter the light buffer - its contribution stays
// with the image based lighting the shading already applies, so it cannot be counted twice.
#define RTXDI_LIGHT_TYPE_POINT       0u
#define RTXDI_LIGHT_TYPE_SPOT        1u
#define RTXDI_LIGHT_TYPE_DIRECTIONAL 2u

// One element of the RTXDI light buffer, a polymorphic light. The buffer holds one element per light
// per frame copy (the SDK convention that lets temporal resampling read the previous frame's lights),
// and the resampling shaders read it back by index through the bridge. Directions are world space and
// point the way the light travels, as the sun light in the frame data does.
struct GpuRtLightInfo
{
  FLOAT4 positionAndRadius;  // xyz = sphere centre, w = sphere radius
  FLOAT4 directionAndType;   // xyz = direction the light travels (spot and directional), w = light type
  FLOAT4 colorAndPower;      // rgb = emitted radiance, w = scalar weight the importance sampling works from
  FLOAT4 coneAngles;         // x = cosine of the inner cone, y = the outer one (spot); z = range for the smooth windowing (0 = infinite), w unused
};

#ifdef __cplusplus
static_assert(sizeof(GpuRtLightInfo) == 64, "GpuRtLightInfo must stay 64 bytes to match the HLSL StructuredBuffer stride");
#endif

#ifdef __cplusplus
// Structured buffer element: C++ and HLSL both pack it tightly (the materials buffer is a
// StructuredBuffer, so no cbuffer-style 16 byte padding is involved), which means the element size
// has to be pinned - a mismatch would shift every material behind the first one.
static_assert(sizeof(GpuMaterialData) == 600, "GpuMaterialData must stay 600 bytes to match the HLSL StructuredBuffer stride");
#endif