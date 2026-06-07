export module Engine.Graphics.RenderPassInstance;

namespace gfx
{
  export enum class ERenderPassInstance
  {
    Undefined,
    InstanceCullCompute,
    MeshletCullCompute,
    MeshletGeo,

    ScreenSpaceText,
    ScreenSpaceComposite,

    DebugDraw,
  };

}