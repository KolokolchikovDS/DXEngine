export module Engine.Graphics.RenderPassInstance;

namespace gfx
{
  export enum class ERenderPassInstance
  {
    Undefined,

    // One-shot bake of the environment cubemaps; runs before everything that samples them.
    EnvironmentBake,

    // Procedural atmosphere lookup tables (transmittance then multiple scattering); both are
    // built before anything that reads the sky.
    AtmosphereLuts,

    // Procedurally generated cloud textures (base shape, detail noise, weather map); built once
    // before anything that samples the cloud field.
    CloudNoise,

    // The march over the cloud layer: the light the clouds scatter and what they leave of what is
    // behind them, before the background composites it.
    Clouds,

    // The shadow the layer casts on the ground, walked along the sun per world column, read by the
    // scene shading.
    CloudShadow,

    // Brute-force shadow wave (scratch buffers, consumed by the shadow depth passes).
    InstanceCullShadow,
    MeshletCullArgsShadow,
    MeshletCullShadow,
    MeshletDrawArgsShadow,

    InstanceCull,
    MeshletCullArgs,
    MeshletCull,
    MeshletDrawArgs,
    MeshletDraw,

    // Far plane background of the lit view, drawn once the opaque early pass has cleared.
    SkyBackground,

    SunShadow,

    SpotShadow,
    PointShadow,

    CullingDepth,
    HzbBuild,
    ResetCounters,

    InstanceCullLate,
    MeshletCullArgsLate,
    MeshletCullLate,
    MeshletDrawArgsLate,
    MeshletDrawLate,

    // Reads the surface targets the geometry pass stored, evaluates the material and shades it into
    // the scene color - the lighting step of the deferred path.
    DeferredShading,

    // One ray per pixel towards the sun against the scene's structure, alpha testing what it hits -
    // the sun shadow source of the ray traced path, read by the shading of the same frame.
    RtShadow,

    DdgiProbeTrace,
    DdgiBounce,

    // The two per probe steps between the trace and the blending: relocating the probes that sit in
    // geometry, and classifying which probes are worth tracing at all.
    DdgiProbeRelocate,
    DdgiProbeClassify,

    DdgiBlendIrradiance,
    DdgiBlendDistance,

    // One ray per half resolution pixel from the surfaces the geometry pass stored - the specular the
    // deferred shading's ambient takes from the environment cube where this pass has a sample.
    RtReflection,

    // A pair of short rays per half resolution pixel out of the surfaces the geometry pass stored: the
    // occlusion the deferred shading's ambient is multiplied by (see RtAOPass).
    RtAODenoise,
    RtAOCommit,
    RtAO,

    // The resampled direct light of the ray traced path: samples the light buffer, resamples against
    // the previous frame, and leaves the direct lighting the shading of the same frame reads.
    RtDi,

    // The transparent list, drawn after the scene color copy the transmissive materials sample.
    MeshletDrawTransparent,

    // Snapshot of the opaque frame for the transmissive materials.
    SceneColorCopy,

    // Aerial perspective over everything the scene drew (opaque and transparent alike).
    AtmosphereFog,

    // XeGTAO chain, writes the shared SsaoHistory through XegtaoResolve.
    XegtaoPrefilter,
    XegtaoMain,
    XegtaoDenoise,
    XegtaoDenoise2,
    XegtaoDenoiseLast,
    XegtaoResolve,

    HzbBuildUpdate,
    MeshletCullUpdate,

    // Bloom pyramid over the finished HDR scene color, added by the tonemap.
    Bloom,

    FrustumDebug,
    ScreenSpaceText,
    Composite,

    DebugDraw,
    RtSmoke,
    // Debug presentation of the G-buffer's surface inputs, written by the geometry pass and resolved
    // into the ray tracing debug target the tonemap already presents.
    GBufferDebug,
    Tonemap,
    DlssUpscale,
  };
}