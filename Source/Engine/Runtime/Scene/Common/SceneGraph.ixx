export module Engine.Runtime.SceneGraph;
export import :Node;
export import :Leaf;

import Engine.Foundation.CoreTypes;

namespace scene
{
  class CSceneGraph
  {
  public:
    CSceneGraph()
    {
    }

    

  private:
    FUniquePtr<CSceneNode> m_root;


    

  };
}