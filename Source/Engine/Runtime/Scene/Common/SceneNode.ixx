export module Engine.Runtime.SceneGraph:Node;
import :Leaf;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
#include <vector>


namespace scene
{
  export class CSceneNode
  {
  public:
    CSceneNode() = default;

    

  private:
    CSceneNode* m_parent = nullptr;
    FVector<CSceneNode> m_children;
    FUniquePtr<CSceneLeaf> m_leaf = nullptr;
    
    Transform m_localTransform;
    
    ESceneContentFlags m_leafContent = ESceneContentFlags::None;
  };
}