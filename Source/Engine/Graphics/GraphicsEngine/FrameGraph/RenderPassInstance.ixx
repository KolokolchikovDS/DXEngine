export module Engine.Graphics.RenderPassInstance;

namespace gfx
{
  export enum class ERenderPassInstance
  {
    Undefined,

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

    // XeGTAO chain, writes the shared SsaoHistory through XegtaoResolve.
    XegtaoPrefilter,
    XegtaoMain,
    XegtaoDenoise,
    XegtaoDenoise2,
    XegtaoDenoiseLast,
    XegtaoResolve,

    HzbBuildUpdate,
    MeshletCullUpdate,

    FrustumDebug,
    ScreenSpaceText,
    Composite,

    DebugDraw,
    Tonemap,
    DlssUpscale,
  };
}