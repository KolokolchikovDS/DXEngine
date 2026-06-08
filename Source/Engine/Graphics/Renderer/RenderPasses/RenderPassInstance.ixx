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

    ScreenSpaceText,
    ScreenSpaceComposite,

    DebugDraw,
  };
}