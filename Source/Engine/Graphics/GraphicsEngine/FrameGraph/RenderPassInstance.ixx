export module Engine.Graphics.RenderPassInstance;

namespace gfx
{
  export enum class ERenderPassInstance
  {
    Undefined,
    
    InstanceCull,
    MeshletCullArgs,
    MeshletCull,
    MeshletDrawArgs,
    MeshletDraw,

    CullingDepth,
    HzbBuild,
    ResetCounters,

    InstanceCullLate,
    MeshletCullArgsLate,
    MeshletCullLate,
    MeshletDrawArgsLate,
    MeshletDrawLate,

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