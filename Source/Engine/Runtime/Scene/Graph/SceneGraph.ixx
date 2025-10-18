export module Engine.Runtime.Scene.Graph;
import :Registry;
import Engine.Runtime.Scene.Node;

import Engine.Foundation.CoreTypes;


namespace scene
{
  export class CSceneGraph
  {
  public:
    using SceneNodeConstCont = CSceneRegistry::SceneNodeConstContainer;
    
    CSceneGraph();

    void update() noexcept;
    
    bool attachNodeToRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode>, NodeId parentId);
    
    FUniquePtr<CSceneNode> detachNode(NodeId);
    
    void destroySceneGraph();

    SceneNodeConstCont getAllNodes() const noexcept;
    SceneNodeConstCont getMeshes() const noexcept;
    SceneNodeConstCont getCameras() const noexcept;
    SceneNodeConstCont getLights() const noexcept;
    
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