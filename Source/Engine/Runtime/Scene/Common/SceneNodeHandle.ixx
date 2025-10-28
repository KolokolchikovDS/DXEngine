export module Engine.Runtime.Scene.NodeHandle;
import Engine.Runtime.Scene.Graph;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import <cassert>;

namespace scene
{
  export class CSceneNodeHandle
  {
  public:
    EntityId id() const noexcept { return m_id; }
    
    const CSceneNode* get() const noexcept;

    
  private:
    friend class CScene;

    CSceneNodeHandle(EntityId id, CSceneGraph& graph)
      : m_id(id),
        m_graph(graph)
    {}

    EntityId m_id;
    CSceneGraph& m_graph;
  };

  const CSceneNode* CSceneNodeHandle::get() const noexcept
  {
    return m_graph.node(m_id);
  }
  
}