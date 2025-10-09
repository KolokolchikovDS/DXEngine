export module Engine.Runtime.SceneGraph;
export import :Node;
export import :Leaf;
import :IdGenerator;

namespace scene
{
  class CSceneGraph
  {
  public:
    CSceneGraph()
    {
      
    }

  private:
    
    CIdGenerator m_idGenerator;
  };
}