export module Engine.Runtime.SceneGraph:Leaf;
import Engine.Foundation.CoreTypes;

namespace scene
{
  export enum class ESceneContentFlags : uint8
  {
    None,
    OpaqueMesh,
    AlphaTestedMesh,
    BlendedMesh,
    Light,
    Camera,
    Animation
};
  
  export class CSceneLeaf
  {
    public:
    CSceneLeaf() = default;

  private:
    
  };
}