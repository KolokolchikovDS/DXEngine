export module Engine.Runtime.Scene.Graph:Registry;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import <cassert>;
import <ranges>;


namespace scene
{
  export using SceneNodeFlatMap      = FHashFlatMap<EntityId, CSceneNode*>;
  export using SceneNodeConstFlatMap = FHashFlatMap<EntityId, const CSceneNode*>;
  
  export class CSceneRegistry
  {
  public:
    friend class CSceneGraph;


    const SceneNodeConstFlatMap& allNodes() const noexcept { return m_nodeRegistry; }
    const SceneNodeConstFlatMap& meshes() const noexcept { return m_meshes; }
    const SceneNodeConstFlatMap& cameras() const noexcept { return m_cameras; }
    const SceneNodeConstFlatMap& lights() const noexcept { return m_lights; }
    const SceneNodeConstFlatMap& emptyNodes() const noexcept { return m_emptyNodes; }

    bool contains(EntityId) const noexcept;
    const CSceneNode* node(EntityId) const noexcept;

    bool validateRegistryNode(const CSceneNode&) const;
    void registerNode(CSceneNode&);

    bool validateUnregisterNode(const CSceneNode&) const;
    void unregisterNode(const CSceneNode&);

    void clear();

  private:
    void recursiveRegisterChildren(CSceneNode&);
    void recursiveUnregisterChildren(const CSceneNode&);

    CSceneNode* nodeMutable(EntityId);

    SceneNodeConstFlatMap m_nodeRegistry;
    SceneNodeConstFlatMap m_meshes;
    SceneNodeConstFlatMap m_cameras;
    SceneNodeConstFlatMap m_lights;
    SceneNodeConstFlatMap m_emptyNodes;
  };


  bool CSceneRegistry::contains(EntityId id) const noexcept
  {
    return m_nodeRegistry.contains(id);
  }

  const CSceneNode* CSceneRegistry::node(EntityId id) const noexcept
  {
    if (const auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
      return it->second;
    return nullptr;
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

  CSceneNode* CSceneRegistry::nodeMutable(EntityId id)
  {
    if (auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
      return const_cast<CSceneNode*>(it->second);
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
    for (const auto& children = node.children(); const auto& pChild : std::views::values(children))
      if (pChild)
        unregisterNode(*pChild);
  }

  void CSceneRegistry::recursiveRegisterChildren(CSceneNode& node)
  {
    for (const auto& children = node.childrenRaw(); const auto pChild : children)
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