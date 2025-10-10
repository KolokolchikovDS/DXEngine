export module Engine.Runtime.SceneGraph;
export import :Node;
export import :Leaf;

import Engine.Foundation.CoreTypes;


namespace scene
{
  export class CSceneGraph
  {
  public:
    using SceneNodeContainer = FHashFlatMap<NodeId, CSceneNode*>;
    
    CSceneGraph() = default;

    void update() noexcept;
    
    bool attachRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode> node, NodeId idDest);
    FUniquePtr<CSceneNode> detachNode(NodeId);
    
    const SceneNodeContainer& getAllNodes() const noexcept { return m_nodeRegistry;}
    const SceneNodeContainer& getMeshes() const noexcept { return m_meshes;}
    const SceneNodeContainer& getCameras() const noexcept { return m_cameras;}
    const SceneNodeContainer& getLights() const noexcept { return m_lights;}

    void destroySceneGraph();
    
  private:
    bool registerNode(CSceneNode*);
    bool registerContent(SceneNodeContainer&, CSceneNode*, auto regIt);
    void unregisterContent(const CSceneNode*);
    bool validateDetachNode(const CSceneNode*) const;
    bool attachNodeToNodeImpl(FUniquePtr<CSceneNode> child, CSceneNode* parent);
    void unregisterSubTreeNodeContent(CSceneNode*);
    
    FUniquePtr<CSceneNode> m_root;
    
    SceneNodeContainer m_nodeRegistry;
    SceneNodeContainer m_meshes;
    SceneNodeContainer m_cameras;
    SceneNodeContainer m_lights;
    SceneNodeContainer m_emptyNodes;
    
  };
}