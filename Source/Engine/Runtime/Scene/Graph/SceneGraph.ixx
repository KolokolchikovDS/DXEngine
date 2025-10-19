export module Engine.Runtime.Scene.Graph;
import :Registry;
export import Engine.Runtime.Scene.Node;
export import Engine.Runtime.IdGenerator;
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

    const SceneNodeConstFlatMap& allNodes() const noexcept;
    const SceneNodeConstFlatMap& meshes() const noexcept;
    const SceneNodeConstFlatMap& cameras() const noexcept;
    const SceneNodeConstFlatMap& lights() const noexcept;
    const SceneNodeConstFlatMap& emptyNodes() const noexcept;
    
    const CSceneNode* node(NodeId id) const noexcept;
    const CSceneNode* root() const noexcept;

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