export module Engine.Runtime.SceneNodeChildManager;
import Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;

namespace scene
{
  class CSceneNode;

  export class CSceneNodeChildManager
  {
  public:
    CSceneNodeChildManager();
    ~CSceneNodeChildManager();

   bool attachChild(FUniquePtr<CSceneNode> pChild);

  private:
    FHashFlatMap<NodeId, FUniquePtr<CSceneNode>> m_children;
  };
}