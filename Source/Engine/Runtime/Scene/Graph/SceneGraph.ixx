export module Engine.Runtime.Scene.Graph;
import :Registry;
import Engine.Runtime.Scene.Node;

import Engine.Foundation.CoreTypes;


namespace scene
{
  export class CSceneGraph
  {
  public:
    CSceneGraph();

    void update() noexcept;
    
    bool attachNodeToRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode>, NodeId parentId);
    
    FUniquePtr<CSceneNode> detachNode(NodeId);
    
    void destroySceneGraph();

    const SceneNodeConstFlatMap& allNodes() const noexcept { return m_registry->allNodes(); }
    const SceneNodeConstFlatMap& meshes() const noexcept { return m_registry->meshes(); }
    const SceneNodeConstFlatMap& cameras() const noexcept { return m_registry->cameras(); }
    const SceneNodeConstFlatMap& lights() const noexcept { return m_registry->lights(); }
    const SceneNodeConstFlatMap& emptyNodes() const noexcept { return m_registry->emptyNodes(); }
    
  private:
    void createRoot();
    void attachNodeToNodeImpl(FUniquePtr<CSceneNode>, CSceneNode*);
    FUniquePtr<CSceneNode> detachNodeImpl(NodeId);
    bool validateAttachingNode(const CSceneNode*, NodeId) const;
    bool validateDetachingNode(NodeId) const;

    FUniquePtr<CSceneRegistry> m_registry;
    FUniquePtr<CSceneNode> m_root;
  };
}