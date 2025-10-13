export module Engine.Runtime.SceneGraph;
export import :Node;
export import :Leaf;
import Engine.Runtime.IdGenerator;

import Engine.Foundation.CoreTypes;


namespace scene
{
  export class CSceneGraph
  {
  public:
    using SceneNodeContainer = FHashFlatMap<NodeId, CSceneNode*>;
    
    CSceneGraph();

    void update() noexcept;
    
    bool attachNodeToRoot(FUniquePtr<CSceneNode>);
    bool attachNodeToNode(FUniquePtr<CSceneNode>, NodeId idDest);
    FUniquePtr<CSceneNode> detachNode(NodeId);
    
    const SceneNodeContainer& getAllNodes() const noexcept { return m_nodeRegistry;}
    const SceneNodeContainer& getMeshes() const noexcept { return m_meshes;}
    const SceneNodeContainer& getCameras() const noexcept { return m_cameras;}
    const SceneNodeContainer& getLights() const noexcept { return m_lights;}

    void destroySceneGraph();
    
  private:
    void createRoot();
    bool registerNode(CSceneNode*);
    bool registerContent(SceneNodeContainer&, CSceneNode*);
    void unregisterContent(const CSceneNode*);
    bool validateAttachingNode(const CSceneNode*, NodeId) const;
    bool validateDetachingNode(const CSceneNode*) const;
    bool attachNodeToNodeImpl(FUniquePtr<CSceneNode>, CSceneNode*);
    void unregisterSubTreeNodeContent(CSceneNode*);
    bool recursiveRegisterChildren(CSceneNode*);
    
    FUniquePtr<CSceneNode> m_root;
    
    SceneNodeContainer m_nodeRegistry;
    SceneNodeContainer m_meshes;
    SceneNodeContainer m_cameras;
    SceneNodeContainer m_lights;
    SceneNodeContainer m_emptyNodes;
    
  };
}