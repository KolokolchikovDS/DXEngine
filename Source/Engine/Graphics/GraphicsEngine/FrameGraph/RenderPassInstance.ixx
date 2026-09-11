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

    Ssao,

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