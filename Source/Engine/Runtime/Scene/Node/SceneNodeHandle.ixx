export module Engine.Runtime.Scene.NodeHandle;
import Engine.Runtime.Scene.Graph;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import <cassert>;

namespace scene
{
  export class CSceneNodeHandle final : public core::IEntityHandle
  {
  public:
    CSceneNodeHandle(EntityId id, CSceneGraph& graph)
  : m_id(id),
    m_graph(graph)
    {}
    
    EntityId id() const  override { return m_id; }
    bool exist() const override { return m_graph.contains(m_id); }
    const core::CEntity* entity() const override { return m_graph.node(m_id); }
    core::EEntityType type() const override { return core::EEntityType::SceneNode; }

    
  
  private:
    EntityId m_id;
    CSceneGraph& m_graph;
  };
}