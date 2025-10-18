export module Engine.Runtime.Scene.Graph:Registry;
import Engine.Runtime.Scene.Node;
import Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <cassert>;


namespace scene
{
  class CSceneRegistry
  {
  public:
    using SceneNodeContainer = FHashFlatMap<NodeId, CSceneNode*>;

        
    const SceneNodeContainer& getAllNodes() const noexcept { return m_nodeRegistry;}
    const SceneNodeContainer& getMeshes() const noexcept { return m_meshes;}
    const SceneNodeContainer& getCameras() const noexcept { return m_cameras;}
    const SceneNodeContainer& getLights() const noexcept { return m_lights;}


    CSceneNode* getRegisteredNode(NodeId);
    bool validateRegistry(const CSceneNode&) const;

    bool registerNode(CSceneNode*);
    bool registerContent(SceneNodeContainer&, CSceneNode*);
    void unregisterContent(const CSceneNode*);
    void unregisterSubTreeNodeContent(CSceneNode*);
    bool recursiveRegisterChildren(CSceneNode*);

    void clear();

  private:
    SceneNodeContainer m_nodeRegistry;
    SceneNodeContainer m_meshes;
    SceneNodeContainer m_cameras;
    SceneNodeContainer m_lights;
    SceneNodeContainer m_emptyNodes;
  };


  CSceneNode* CSceneRegistry::getRegisteredNode(NodeId id)
  {
    if ( auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
      return it->second;
    return nullptr;
  }

  bool CSceneRegistry::validateRegistry(const CSceneNode& node) const
  {
    if (m_nodeRegistry.contains(node.id()))
    {
      logError("Node Id: ", node.id(), " is already attached");
      return false;
    }
    return true;
  }

  bool CSceneRegistry::registerNode(CSceneNode* pNode)
  {
    assert(pNode);

    if (pNode->haveChildren())
      recursiveRegisterChildren(pNode);

    m_nodeRegistry.emplace(pNode->id(), pNode);

    switch (pNode->contentFlag())
    {
    case ESceneContentFlag::Mesh:
      return registerContent(m_meshes, pNode);

    case ESceneContentFlag::Camera:
      return registerContent(m_cameras, pNode);

    case ESceneContentFlag::Light:
      return registerContent(m_lights, pNode);

    case ESceneContentFlag::None:
      return registerContent(m_emptyNodes, pNode);

    default:
      m_nodeRegistry.erase(pNode->id());
      return false;
    }
  }

  bool CSceneRegistry::registerContent(SceneNodeContainer& cont, CSceneNode* pNode)
  {
    if (auto [it, res] = cont.try_emplace(pNode->id(), pNode); res)
      return true;

    m_nodeRegistry.erase(pNode->id());
    return false;
  }

  void CSceneRegistry::unregisterContent(const CSceneNode* pNode)
  {
    assert(pNode);

    switch (pNode->contentFlag())
    {
    case ESceneContentFlag::Mesh:
      m_meshes.erase(pNode->id());
      break;
    case ESceneContentFlag::Camera:
      m_cameras.erase(pNode->id());
      break;
    case ESceneContentFlag::Light:
      m_lights.erase(pNode->id());
      break;
    case ESceneContentFlag::None:
      m_emptyNodes.erase(pNode->id());
      break;
    }
  }

  void CSceneRegistry::unregisterSubTreeNodeContent(CSceneNode* pNode)
  {
    assert(pNode);
    if (pNode->haveChildren())
      for (const auto& children = pNode->children(); const auto& child : children)
        unregisterSubTreeNodeContent(child);
    unregisterContent(pNode);
    m_nodeRegistry.erase(pNode->id());
  }

  bool CSceneRegistry::recursiveRegisterChildren(CSceneNode* pNode)
  {
    assert(pNode);
    for (const auto& children = pNode->children(); const auto pChild : children)
    {
      const auto childRegRes = registerNode(pChild);
      if (!childRegRes)
      {
        logError("CSceneGraph::recursiveRegisterChildren Node Id:", pChild->id(), " Failed to register.");
        return false;
      }
    }
    return true;
  }

  void CSceneRegistry::clear()
  {
    m_nodeRegistry.clear();
    m_meshes.clear();
    m_cameras.clear();
    m_lights.clear();
    m_emptyNodes.clear();
  }
}