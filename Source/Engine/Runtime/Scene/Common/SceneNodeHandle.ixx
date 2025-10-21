export module Engine.Runtime.Scene.NodeHandle;
import Engine.Runtime.Scene.Graph;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import <cassert>;

namespace scene
{
  export class CSceneNodeHandle
  {
  public:
    NodeId id() const noexcept { return m_id; }
    
    const CSceneNode* get() const noexcept;

    
  private:
    friend class CScene;

    CSceneNodeHandle(NodeId id, CSceneGraph& graph)
      : m_id(id),
        m_graph(graph)
    {}

    NodeId m_id;
    CSceneGraph& m_graph;
  };

  const CSceneNode* CSceneNodeHandle::get() const noexcept
  {
    return m_graph.node(m_id);
  }
  
}