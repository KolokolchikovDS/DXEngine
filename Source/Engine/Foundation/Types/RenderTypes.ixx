module;
#include <Shared/SharedRenderTypes.h>
export module Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Math;
import Engine.Foundation.IdsExport;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Blob;

export namespace core
{
  struct WindowDimensions
  {
    int32 width;
    int32 height;
  };

  struct PipelineStatistics
  {
    uint64 IAVertices{};
    uint64 IAPrimitives{};
    uint64 VSInvocations{};
    uint64 CInvocations{};
    uint64 CPrimitives{};
    uint64 PSInvocations{};
    uint64 CSInvocations{};
    uint64 ASInvocations{};
    uint64 MSInvocations{};
    uint64 MSPrimitives{};
  };

  struct RawMeshData
  {
    using VertexType = RawVertex;
    using IndexType  = uint32;

    FVector<RawVertex> vertices;
    FVector<IndexType> indices;
    int32 materialIdx{-1};
    int32 meshIndex{-1};
  };

  struct MeshletGeometry
  {
    FVector<VertexPosition> vertexPos;
    FVector<VertexAttribute> vertexAttrs;
    FVector<Meshlet> meshlets;
    FVector<MeshletBounds> meshletBounds;
    FVector<uint32> meshletTriangleIndices;
    FVector<MeshLod> lods;
    // Ray tracing geometry of the same mesh: LOD0 as a flat triangle list over float32 vertices
    // (position and the first UV channel, RT_VERTEX_STRIDE_FLOATS floats each). The meshlet data
    // above is quantized and organized per meshlet, which the acceleration structures cannot read.
    FVector<float> rtVertices;
    FVector<uint32> rtIndices;
    Vec4 meshBounds;
    int32 materialIdx{-1};
    // Coarsest LOD whose tracked error fits the shadow bound (LOD0 always qualifies).
    uint32 shadowLodIndex{0};
  };

  enum class EImageEncoding : uint8
  {
    Unknown,
    PNG,
    JPEG,
    KTX2,
    DDS,
    TGA,
    HDR,
    WEBP
  };

  struct RawTextureData
  {
    FVector<std::byte> encodedBytes;
    EImageEncoding encoding{EImageEncoding::Unknown};
    FString debugName;
    uint64 contentHash{0};
  };

  enum class ETextureSemantic : uint8
  {
    BaseColor,
    Emissive,
    Normal,
    MetallicRoughness,
    SpecGloss,
    Occlusion,
    Specular,      // KHR_materials_specular strength, alpha channel, linear
    SpecularColor, // KHR_materials_specular F0 color, sRGB
    Transmission,  // KHR_materials_transmission factor, red channel, linear
    Thickness,     // KHR_materials_volume thickness, green channel, linear
    Clearcoat,          // KHR_materials_clearcoat intensity, red channel, linear
    ClearcoatRoughness, // KHR_materials_clearcoat roughness, green channel, linear
    SheenColor,         // KHR_materials_sheen color, rgb, sRGB
    SheenRoughness,     // KHR_materials_sheen roughness, alpha channel, linear
    Anisotropy,         // KHR_materials_anisotropy direction (rg) and strength (b), linear
  };

  struct DecodedTextureData
  {
    FVector<std::byte> pixels;
    uint32 width      = 0;
    uint32 height     = 0;
    uint32 mipLevels  = 1;
    uint32 dxgiFormat = 0;
    FString debugName;
    bool valid = false;
  };

  struct TextureSlot
  {
    int32 imageIndex{-1};
    uint32 uvChannel{0};
    int32 samplerIndex{-1};
    Vec2 uvOffset{0.0f, 0.0f};
    Vec2 uvScale{1.0f, 1.0f};
    float uvRotation{0.0f};
    bool hasTransform{false};
  };

  enum class ESamplerMagFilter : uint8
  {
    Nearest,
    Linear
  };

  enum class ESamplerMinFilter : uint8
  {
    Nearest,
    Linear,
    NearestMipmapNearest,
    LinearMipmapNearest,
    NearestMipmapLinear,
    LinearMipmapLinear
  };

  enum class ESamplerWrap : uint8
  {
    Clamp,
    Repeat,
    Mirror
  };

  struct RawSamplerData
  {
    ESamplerMagFilter magFilter{ESamplerMagFilter::Linear};
    ESamplerMinFilter minFilter{ESamplerMinFilter::LinearMipmapLinear};
    ESamplerWrap wrapS{ESamplerWrap::Repeat};
    ESamplerWrap wrapT{ESamplerWrap::Repeat};
  };

  enum class EAlphaMode : uint8
  {
    Opaque,
    Mask,
    Blend,
  };

  struct RawMaterialData
  {
    TextureSlot baseColor;
    TextureSlot metallicRoughness;
    TextureSlot normal;
    TextureSlot occlusion;
    TextureSlot emissive;
    TextureSlot specular;
    TextureSlot specularColor;
    TextureSlot transmission;
    TextureSlot thickness;
    TextureSlot clearcoat;
    TextureSlot clearcoatRoughness;
    TextureSlot clearcoatNormal;
    TextureSlot sheenColor;
    TextureSlot sheenRoughness;
    TextureSlot anisotropy;

    Vec4 baseColorFactor{1.0f, 1.0f, 1.0f, 1.0f};
    float metallicFactor{1.0f};
    float roughnessFactor{1.0f};
    Vec4 emissiveFactor{0.0f, 0.0f, 0.0f, 0.0f};

    EAlphaMode alphaMode{EAlphaMode::Opaque};
    float alphaCutoff{0.5f};
    bool hasSpecGloss{false};
    bool doubleSided{false};
    bool unlit{false};

    float normalScale{1.0f};
    float occlusionStrength{1.0f};
    float emissiveStrength{1.0f};

    float specularFactor{1.0f};
    Vec3 specularColorFactor{1.0f, 1.0f, 1.0f};
    float ior{1.5f};

    // KHR_materials_transmission: how much of the light that enters the surface is transmitted instead
    // of diffusely re-emitted. KHR_materials_volume: a non-zero thickness turns the surface into a
    // volume boundary whose interior absorbs by attenuationColor over attenuationDistance
    // (3e38 stands in for the spec's +Infinity, which absorbs nothing).
    float transmissionFactor{0.0f};
    float thicknessFactor{0.0f};
    Vec3 attenuationColor{1.0f, 1.0f, 1.0f};
    float attenuationDistance{3.0e38f};

    // KHR_materials_clearcoat: a dielectric coat with a fixed F0 of 0.04 lying over the base material.
    // The intensity and roughness maps are separate images (red and green channels respectively), and
    // the coat may carry its own normal map with its own scale.
    float clearcoatFactor{0.0f};
    float clearcoatRoughnessFactor{0.0f};
    float clearcoatNormalScale{1.0f};

    // KHR_materials_sheen: a cloth layer over the base. sheenColor = sheenColorFactor * sRGB sheen color
    // texture, sheenRoughness = sheenRoughnessFactor * the roughness texture's alpha. A zero colour
    // disables the whole layer (the spec's own rule), so the factors alone carry the feature.
    Vec3 sheenColorFactor{0.0f, 0.0f, 0.0f};
    float sheenRoughnessFactor{0.0f};

    // KHR_materials_anisotropy: strength and the direction (radians, counter-clockwise from the tangent)
    // in which the specular elongates. The optional texture's red and green carry a direction in [-1, 1]
    // tangent space that the rotation is applied to, its blue scales the strength.
    float anisotropyStrength{0.0f};
    float anisotropyRotation{0.0f};

    FString debugName;
  };

  enum class ELightType : uint8
  {
    Directional,
    Point,
    Spot
  };

  struct RawCamera
  {
    FString debugName;
    int32 nodeIndex    = -1;
    float yfov         = 0.0f;
    float aspect       = 0.0f;
    float znear        = 0.1f;
    float zfar         = 1000.0f;
    bool isPerspective = true;
  };

  struct RawLight
  {
    FString debugName;
    int32 nodeIndex      = -1;
    ELightType type      = ELightType::Point;
    Vec3 color           = {1.0f, 1.0f, 1.0f};
    float intensity      = 1.0f;
    float range          = 0.0f;
    float innerConeAngle = 0.0f;
    float outerConeAngle = 0.0f;
  };

  struct RawNode
  {
    FString debugName;
    Matrix localTransform = {};
    int32 parentIndex     = -1;
    int32 meshIndex       = -1;
    int32 cameraIndex     = -1;
    int32 lightIndex      = -1;
  };

  struct RawSceneData
  {
    FVector<RawTextureData> images;
    FVector<RawSamplerData> samplers;
    FVector<RawMaterialData> materials;
    FVector<RawMeshData> meshes;
    FVector<RawNode> nodes;
    FVector<int32> rootNodes;
    FVector<RawCamera> cameras;
    FVector<RawLight> lights;
    bool valid = false;
  };
  
  struct SceneNode
  {
    FString debugName;
    Matrix worldTransform = {};
    int32 meshIndex       = -1;
    int32 materialIndex   = -1;
    int32 cameraIndex     = -1;
    int32 lightIndex      = -1;
    Vec4 bounds;
  };
  
  struct PreparedMeshAndMaterials
  {
    FVector<MeshletGeometry> geometries;
    FVector<RawMaterialData> materials;
    FVector<DecodedTextureData> textures;
  };
  
  struct MeshRange
  {
    uint32 firstMesh;
    uint32 meshCount;
  };

  struct LoadedScene
  {
    FVector<CGpuMeshId> meshes;
    FVector<Vec4> meshBounds;
    FVector<MeshRange> meshRanges;
    FVector<CMaterialId> materials;
    FVector<Vec4> lightFixtures; // per geometry: xyz = color, w = intensity; zero intensity = not a light
    FVector<SceneNode> nodes;
    FVector<RawCamera> cameras;
    FVector<RawLight> lights;
    // Horizontal area-weighted front direction for initial camera framing; zero when undefined.
    Vec3 dominantFacing{};
    bool valid = false;
  };

  struct RenderBatch
  {
    CGpuMeshId meshId;
    uint32 firstInstance;
    uint32 instanceCount;
  };

  struct RenderPayload
  {
    const CameraData& camera;
    const CameraData& cullingCamera;
    const FVector<InstanceTransform>& instanceTransforms;
    const FVector<RenderBatch>& batches;
    const FVector<CharacterRenderPayload>& characters;
    const FVector<DebugLineRenderItem>& debugLines;
    const FVector<LightData>& lights;
    uint32 renderMode = RENDER_MODE_LIT;
    // Lighting path: false keeps the forward pixel shader, true stores surfaces in the G-buffer and
    // shades them in the deferred pass.
    bool deferredShading = false;
    uint32 cullingFlags = CULL_FLAG_CPU | CULL_FLAG_GPU_INSTANCE | CULL_FLAG_GPU_MESHLET;
    bool gpuStatsEnabled = false;
    Vec4 debugPanelRect{}; // x, y, w, h in pixels; zero size hides the panel
    SunData sun{};
    bool ssaoEnabled = true;
    bool cloudShadowsEnabled = true;
    // The ray traced lighting path: sun shadows come from RtShadowPass instead of the cascades.
    bool rtShadowsEnabled = false;

    // The resampled direct light of the ray traced path: the shading reads the lighting the resampling
    // pass leaves instead of shading the sun and the local lights itself.
    bool rtDiEnabled = false;
    // ReSTIR spatio-temporal reuse within the resampling pass: off leaves the resampling at the
    // pixel's own initial samples (noisy, but history-free) - the isolation switch between the
    // initial sampling and everything temporal.
    bool rtResamplingEnabled = true;
    // The denoise step of the ray traced lighting: the upscaler reconstructs the frame from the noisy
    // resampling output and the guides the shading pass leaves (DLSS ray reconstruction). Off keeps
    // the plain upscale and shows the raw result - the comparison the denoise is accepted on.
    bool dlssRayReconstruction = true;
    // The traced indirect light of the ray traced path: the probe volume stands in for the
    // environment's diffuse irradiance where it covers the scene, and the cubes keep it outside the
    // volume. Off leaves the ambient to the cubes alone - the stage's own A/B switch.
    bool ddgiEnabled = false;
    // The lighting scenario of the frame: true stages the ray traced light buffer for the night look
    // (the fixtures alone), false for the day one (the sun alone). The day and night modes set it, and
    // it stays where it is while a debug view is active, so a debug view inspects the light set the
    // scene is actually lit by.
    bool nightLighting = false;
    // The traced specular reflections of the ray traced path: the deferred shading takes the environment
    // cube's prefiltered specular back out where the reflection pass has a sample (see
    // tracedSpecularAmbient). Off keeps the specular ambient exactly as it was.
    bool rtReflectionsEnabled = false;
    // The traced ambient occlusion of the ray traced path: the ambient's occlusion comes from a pair
    // of short rays per pixel instead of the screen space estimate (see RtAOPass). Off keeps the
    // screen space one, which is what the raster paths always have.
    bool rtAOEnabled = false;

  // How much of the second bounce a probe ray picks up, as a multiple of the base share: zero on the
  // frames the traced indirect light is being looked at without it, so the two can be told apart.
  float ddgiBounceScale = 1.0f;

    // The world space bounds of the loaded scene, or false while no scene is loaded. The traced indirect
    // light's probe volume is fitted to them: the volume belongs to the scene, so its grid covers the
    // whole of it and stays where it is while the camera moves through it.
    bool sceneBoundsValid = false;
    Vec4 sceneBoundsMin{};
    Vec4 sceneBoundsMax{};
  };

  struct DebugInfoData
  {
    uint32 entityCount = 0;

    Vec3 cameraPosition{};
    Vec3 cameraRotationDegrees{};

    uint64 gpuLocalUsageBytes  = 0;
    uint64 gpuLocalBudgetBytes = 0;

    uint64 bufferMemoryBytes          = 0;
    uint64 transientBufferMemoryBytes = 0;
    uint64 geometryBufferMemoryBytes  = 0;
    uint64 renderTargetMemoryBytes    = 0;
    uint64 textureMemoryBytes         = 0;

    uint32 meshCount     = 0;
    uint32 materialCount = 0;
    uint32 textureCount  = 0;

    bool gpuCountersValid = false;
    uint32 totalInstances  = 0; // instances submitted to the GPU pipeline this frame
    uint32 totalMeshlets   = 0; // selected-LOD meshlets over every instance
    uint32 totalTriangles  = 0; // selected-LOD triangles over every instance
    uint32 culledInstances = 0; // instances rejected by instance-level culling
    uint32 culledMeshlets  = 0; // meshlets not drawn (frustum, subpixel, HZB)
    uint32 culledTriangles = 0; // triangles of the culled meshlets
    uint32 drawnInstances  = 0; // instances that passed instance-level culling
    uint32 drawnMeshlets   = 0; // meshlet render items actually drawn
    uint32 drawnTriangles  = 0; // triangles of the drawn meshlets
    uint32 occludedMeshlets = 0; // meshlets rejected specifically by the HZB test
    uint32 frustumCulledMeshlets  = 0; // late-pass meshlets rejected by the frustum tests
    uint32 subpixelCulledMeshlets = 0; // late-pass meshlets rejected by the subpixel test
    uint32 hzbTestedMeshlets      = 0; // late-pass meshlets tested against the HZB

    bool passTimesValid = false;
    FVector<float> passTimesMs;
    FVector<FString> passNames;

    FString upscalerName; // "Off", "DLAA", "DLSS Quality", ...
    FString aoBackendName; // "On", "Off"
    FString cloudShadowName; // "On", "Off"
    FString renderPathName; // "Forward", "Deferred", "Ray Traced"
  };
}