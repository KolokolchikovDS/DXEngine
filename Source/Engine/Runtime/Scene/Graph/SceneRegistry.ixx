export module Engine.Runtime.Scene.Graph:Registry;
import Engine.Runtime.Scene.Node;
import Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;
import <cassert>;


namespace scene
{
  export class CSceneRegistry
  {
  public:
    using SceneNodeContainer      = FHashFlatMap<NodeId, CSceneNode*>;
    using SceneNodeConstContainer = FHashFlatMap<NodeId, const CSceneNode*>;

    SceneNodeConstContainer& getAllNodes() const noexcept;
    SceneNodeConstContainer& getMeshes() const noexcept;
    SceneNodeConstContainer& getCameras() const noexcept;
    SceneNodeConstContainer& getLights() const noexcept;
    
    bool validateRegistryNode(const CSceneNode&) const;
    void registerNode(CSceneNode&);

    bool validateUnregisterNode(const CSceneNode&) const;
    void unregisterNode(const CSceneNode&);

    CSceneNode* getRegisteredNode(NodeId);

    void clear();

  private:
    void recursiveRegisterChildren(CSceneNode&);
    void recursiveUnregisterChildren(const CSceneNode&);

    SceneNodeContainer m_nodeRegistry;
    SceneNodeContainer m_meshes;
    SceneNodeContainer m_cameras;
    SceneNodeContainer m_lights;
    SceneNodeContainer m_emptyNodes;
  };


  CSceneRegistry::SceneNodeConstContainer& CSceneRegistry::getAllNodes() const noexcept
  {
  }

  CSceneRegistry::SceneNodeConstContainer& CSceneRegistry::getMeshes() const noexcept
  {
  }

  CSceneRegistry::SceneNodeConstContainer& CSceneRegistry::getCameras() const noexcept
  {
  }

  CSceneRegistry::SceneNodeConstContainer& CSceneRegistry::getLights() const noexcept
  {
  }

  bool CSceneRegistry::validateRegistryNode(const CSceneNode& node) const
  {
    if (!node.haveChildren())
    {
      if (m_nodeRegistry.contains(node.id()))
        return false;
      return true;
    }

    for (const auto subtreeIds = node.subtreeIds(); auto id : subtreeIds)
      if (m_nodeRegistry.contains(id))
        return false;
    return true;
  }

  void CSceneRegistry::registerNode(CSceneNode& node)
  {
    const auto id = node.id();
    m_nodeRegistry.emplace(id, &node);

    switch (node.contentFlag())
    {
    case ESceneContentFlag::Mesh:
      m_meshes.emplace(id, &node);
      break;
    case ESceneContentFlag::Camera:
      m_cameras.emplace(id, &node);
      break;
    case ESceneContentFlag::Light:
      m_lights.emplace(id, &node);
      break;
    case ESceneContentFlag::None:
      m_emptyNodes.emplace(id, &node);
      break;
    }

    if (node.haveChildren())
      recursiveRegisterChildren(node);
  }

  bool CSceneRegistry::validateUnregisterNode(const CSceneNode& node) const
  {
    if (!node.haveChildren())
    {
      if (m_nodeRegistry.contains(node.id()))
        return true;
      return false;
    }

    for (const auto subtreeIds = node.subtreeIds(); auto id : subtreeIds)
      if (!m_nodeRegistry.contains(id))
        return false;
    return true;
  }

  CSceneNode* CSceneRegistry::getRegisteredNode(NodeId id)
  {
    if (auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
      return it->second;
    return nullptr;
  }

  void CSceneRegistry::unregisterNode(const CSceneNode& node)
  {
    const auto id = node.id();

    m_nodeRegistry.erase(node.id());

    switch (node.contentFlag())
    {
    case ESceneContentFlag::Mesh:
      m_meshes.erase(id);
      break;
    case ESceneContentFlag::Camera:
      m_cameras.erase(id);
      break;
    case ESceneContentFlag::Light:
      m_lights.erase(id);
      break;
    case ESceneContentFlag::None:
      m_emptyNodes.erase(id);
      break;
    }

    if (node.haveChildren())
      recursiveUnregisterChildren(node);
  }

  void CSceneRegistry::recursiveUnregisterChildren(const CSceneNode& node)
  {
    for (const auto& children = node.children(); const auto pChild : children)
      if (pChild)
        unregisterNode(*pChild);
  }

  void CSceneRegistry::recursiveRegisterChildren(CSceneNode& node)
  {
    for (const auto& children = node.children(); const auto pChild : children)
      if (pChild)
        registerNode(*pChild);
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