export module Engine.Runtime.Scene.Graph;
import :Registry;
export import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;


namespace scene
{
  export class CSceneGraph
  {
  public:
    CSceneGraph();

    void update() noexcept;

    bool attachNodeToRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode>, EntityId parentId);

    FUniquePtr<CSceneNode> detachNode(EntityId);

    void destroySceneGraph();

    const SceneNodeConstFlatMap& allNodes() const noexcept;
    const SceneNodeConstFlatMap& meshes() const noexcept;
    const SceneNodeConstFlatMap& cameras() const noexcept;
    const SceneNodeConstFlatMap& lights() const noexcept;
    const SceneNodeConstFlatMap& emptyNodes() const noexcept;

    bool contains(EntityId) const noexcept;
    const CSceneNode* node(EntityId) const noexcept;
    const CSceneNode* root() const noexcept;
  
  private:
    void createRoot();
    void attachNodeToNodeImpl(FUniquePtr<CSceneNode>, CSceneNode*);
    FUniquePtr<CSceneNode> detachNodeImpl(EntityId);
    bool validateAttachingNode(const CSceneNode*, EntityId) const;
    bool validateDetachingNode(EntityId) const;

    FUniquePtr<CSceneRegistry> m_registry;
    FUniquePtr<CSceneNode> m_root;
  };
}