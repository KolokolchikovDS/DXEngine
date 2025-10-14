module Engine.Runtime.SceneGraph;
import :Leaf;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import Engine.Runtime.IdGenerator;
import <cassert>;

scene::CSceneGraph::CSceneGraph()
{
  createRoot();
}

void scene::CSceneGraph::update() noexcept
{
  if (m_root)
    m_root->update();
}

bool scene::CSceneGraph::attachNodeToRoot(FUniquePtr<CSceneNode> pNode)
{
  return attachNodeToNodeImpl(std::move(pNode), m_root.get());
}

bool scene::CSceneGraph::attachNodeToNode(FUniquePtr<CSceneNode> pNode, NodeId idDest)
{
  assert(pNode);
  if (validateAttachingNode(pNode.get(), idDest))
    return attachNodeToNodeImpl(std::move(pNode), m_nodeRegistry.at(idDest));
  return false;
}

FUniquePtr<scene::CSceneNode> scene::CSceneGraph::detachNode(NodeId id)
{
  if (auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
  {
    auto [key, pNode] = *it;
    if (!validateDetachingNode(pNode))
      return nullptr;

    unregisterSubTreeNodeContent(pNode);
    const auto parentId = pNode->parent()->id();
    auto pParent        = m_nodeRegistry.at(parentId);
    return pParent->detachChild(id);
  }
  return nullptr;
}

void scene::CSceneGraph::destroySceneGraph()
{
  m_nodeRegistry.clear();
  m_meshes.clear();
  m_cameras.clear();
  m_lights.clear();
  m_emptyNodes.clear();
  m_root.reset();
}

void scene::CSceneGraph::createRoot()
{
  m_root = makeUniquePtr<CSceneNode>(c_rootId, "RootNode", makeUniquePtr<CSceneLeaf>("RootContent"), true);
  assert(m_root);
  m_nodeRegistry.emplace(m_root->id(), m_root.get());
  m_emptyNodes.emplace(m_root->id(), m_root.get());
}

bool scene::CSceneGraph::registerNode(CSceneNode* pNode)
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

bool scene::CSceneGraph::registerContent(SceneNodeContainer& cont, CSceneNode* pNode)
{
  if (auto [it, res] = cont.try_emplace(pNode->id(), pNode); res)
    return true;

  m_nodeRegistry.erase(pNode->id());
  return false;
}

void scene::CSceneGraph::unregisterContent(const CSceneNode* pNode)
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

bool scene::CSceneGraph::validateAttachingNode(const CSceneNode* pChild, NodeId idDest) const
{
  if (!m_nodeRegistry.contains(idDest))
  {
    logError("CSceneGraph::validateAttachingNode - Destination Node to attaching with Id: ", idDest, " not found.");
    return false;
  }

  if (pChild->parent())
  {
    logError("CSceneGraph::validateAttachingNode - Child ID: ", pChild->id(), " already attached ");
    return false;
  }

  const auto pParent = m_nodeRegistry.at(idDest);
  if (pParent->parent() && pParent->parent()->id() == pChild->id())
  {
    logError("CSceneGraph::validateAttachingNode - Attempt cyclic attaching");
    return false;
  }

  if (m_nodeRegistry.contains(pChild->id()))
  {
    logError("CSceneGraph::validateAttachingNode - Node Id: ", pChild->id(), " is already attached");
    return false;
  }
  return true;
}

bool scene::CSceneGraph::validateDetachingNode(const CSceneNode* pNode) const
{
  const auto id = pNode->id();

  if (!m_nodeRegistry.contains(id))
  {
    logError("CSceneGraph::validateDetachingNode - Node Id: ", id, " not registered");
    return false;
  }

  if (id == m_root->id())
  {
    logError("CSceneGraph::validateDetachingNode - Attempt to detach root node ");
    return false;
  }

  if (!pNode->parent())
  {
    logError("CSceneGraph::validateDetachingNode - Node has no parent");
    return false;
  }

  if (!m_nodeRegistry.contains(pNode->parent()->id()))
  {
    logError("CSceneGraph::validateDetachingNode - Parent node does not registry in m_nodeRegistry");
    return false;
  }

  switch (pNode->contentFlag())
  {
  case ESceneContentFlag::Mesh:
    if (!m_meshes.contains(id))
    {
      logError("CSceneGraph::validateDetachingNode - StaticMesh Id: ", id, " not registered");
      return false;
    }
    break;
  case ESceneContentFlag::Camera:
    if (!m_cameras.contains(pNode->id()))
    {
      logError("CSceneGraph::validateDetachingNode - Camera Id: ", id, " not registered");
      return false;
    }
    break;
  case ESceneContentFlag::Light:
    if (!m_lights.contains(pNode->id()))
    {
      logError("CSceneGraph::validateDetachingNode - Light Id: ", id, " not registered");
      return false;
    }
    break;
  case ESceneContentFlag::None:
    if (!m_emptyNodes.contains(pNode->id()))
    {
      logError("CSceneGraph::validateDetachingNode - Empty Node Id: ", id, " not registered");
      return false;
    }
    break;
  }
  return true;
}

bool scene::CSceneGraph::attachNodeToNodeImpl(FUniquePtr<CSceneNode> pChildUnique, CSceneNode* pParent)
{
  assert(pChildUnique && pParent);

  const auto pChild = pChildUnique.get();

  if (pParent->attachChild(std::move(pChildUnique)))
    if (registerNode(pChild))
      return true;

  logError("CSceneGraph::attachNodeToNodeImpl - Can't attach node with Id: ", pChild->id());
  auto detached = pParent->detachChild(pChild->id());
  return false;
}

void scene::CSceneGraph::unregisterSubTreeNodeContent(CSceneNode* pNode)
{
  assert(pNode);
  if (pNode->haveChildren())
    for (const auto& children = pNode->getChildren(); const auto& child : children)
      unregisterSubTreeNodeContent(child);
  unregisterContent(pNode);
  m_nodeRegistry.erase(pNode->id());
}

bool scene::CSceneGraph::recursiveRegisterChildren(CSceneNode* pNode)
{
  for (const auto& children = pNode->getChildren(); const auto pChild : children)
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