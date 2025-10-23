export module Engine.Runtime.Scene;
import :NodeFactory;
import Engine.Runtime.Scene.Graph;
import Engine.Runtime.Scene.NodeHandle;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;

namespace scene
{
  export class CScene
  {
  public:
    CScene() = default;

    CSceneNodeHandle spawnSceneObject(FString name, Transform worldTransform, FUniquePtr<CSceneLeaf> content);
    
    

  private:
    CSceneGraph m_graph;
    CSceneNodeFactory m_factory;
  };
}