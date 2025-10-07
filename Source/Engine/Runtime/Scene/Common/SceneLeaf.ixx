export module Engine.Runtime.SceneGraph:Leaf;
import Engine.Foundation.CoreTypes;

namespace scene
{
  export enum class ESceneContentFlag : uint8
  {
    None,
    OpaqueMesh,
    AlphaTestedMesh,
    Light,
    Camera
  };

  export class CSceneLeaf
  {
  public:
    CSceneLeaf() = default;

    ESceneContentFlag contentFlag() const noexcept {return m_contentFlag;}

  private:
    ESceneContentFlag m_contentFlag = ESceneContentFlag::None;
  };
}