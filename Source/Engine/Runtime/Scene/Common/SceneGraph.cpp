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
  m_root->update();
}

bool scene::CSceneGraph::attachNodeToRoot(FUniquePtr<CSceneNode> pNode)
{
  return attachNodeToNodeImpl(std::move(pNode), m_root.get());
}

bool scene::CSceneGraph::attachNodeToNode(FUniquePtr<CSceneNode> pNode, NodeId idDest)
{
  assert(pNode);
  if (auto destIt = m_nodeRegistry.find(idDest); destIt != m_nodeRegistry.end())
    return attachNodeToNodeImpl(std::move(pNode), destIt->second);
  logError("CSceneGraph::attachNodeToNode - Destination Node with Id: ", idDest, " not found.");
  return false;
}

FUniquePtr<scene::CSceneNode> scene::CSceneGraph::detachNode(NodeId id)
{
  if (auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
  {
    auto [key, pNode] = *it;
    if (!validateDetachNode(pNode))
      return nullptr;

    unregisterSubTreeNodeContent(pNode);
    const auto parentId = pNode->parent()->id();
    auto pParent         = m_nodeRegistry.at(parentId);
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
}

bool scene::CSceneGraph::registerNode(CSceneNode* pNode)
{
  assert(pNode);

  if (pNode->haveChildren())
    for (auto children = pNode->getChildren(); auto child : children)
    {
      const auto childRegRes = registerNode(child);
      if (!childRegRes)
      {
        logError("CSceneGraph::registerNode Node Id:", child->id(), " Failed to register.");
        return false;
      }
    }

  auto [regIt, res] = m_nodeRegistry.try_emplace(pNode->id(), pNode);
  if (!res)
    return false;

  switch (pNode->contentFlag())
  {
  case ESceneContentFlag::Mesh:
    return registerContent(m_meshes, pNode, regIt);

  case ESceneContentFlag::Camera:
    return registerContent(m_cameras, pNode, regIt);

  case ESceneContentFlag::Light:
    return registerContent(m_lights, pNode, regIt);

  case ESceneContentFlag::None:
    return registerContent(m_emptyNodes, pNode, regIt);

  default:
    m_nodeRegistry.erase(regIt);
    return false;
  }
}

bool scene::CSceneGraph::registerContent(SceneNodeContainer& cont, CSceneNode* pNode, auto regIt)
{
  if (auto [it, res] = cont.try_emplace(pNode->id(), pNode); res)
    return true;

  m_nodeRegistry.erase(regIt);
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

bool scene::CSceneGraph::validateDetachNode(const CSceneNode* pNode) const
{
  const auto id = pNode->id();

  if (!m_nodeRegistry.contains(id))
  {
    logError("CSceneGraph::validateDetachNode - Node Id: ", id, " not registered");
    return false;
  }

  if (id != m_root->id())
  {
    logError("CSceneGraph::validateDetachNode - Attempt to detach root node ");
    return false;
  }

  if (!pNode->parent())
  {
    logError("CSceneGraph::detachNode - Node has no parent");
    return false;
  }

  if (!m_nodeRegistry.contains(pNode->parent()->id()))
  {
    logError("CSceneGraph::detachNode - Parent node does not registry in m_nodeRegistry");
    return false;
  }

  switch (pNode->contentFlag())
  {
  case ESceneContentFlag::Mesh:
    if (!m_meshes.contains(id))
    {
      logError("CSceneGraph::validateDetachNode - StaticMesh Id: ", id, " not registered");
      return false;
    }
    break;
  case ESceneContentFlag::Camera:
    if (!m_cameras.contains(pNode->id()))
    {
      logError("CSceneGraph::validateDetachNode - Camera Id: ", id, " not registered");
      return false;
    }
    break;
  case ESceneContentFlag::Light:
    if (!m_lights.contains(pNode->id()))
    {
      logError("CSceneGraph::validateDetachNode - Light Id: ", id, " not registered");
      return false;
    }
    break;
  case ESceneContentFlag::None:
    if (!m_emptyNodes.contains(pNode->id()))
    {
      logError("CSceneGraph::validateDetachNode - Empty Node Id: ", id, " not registered");
      return false;
    }
    break;
  }
  return true;
}

bool scene::CSceneGraph::attachNodeToNodeImpl(FUniquePtr<CSceneNode> child, CSceneNode* parent)
{
  assert(child && parent);

  if (child->parent())
  {
    logError("CSceneGraph::attachNodeToNodeImpl - Child ID: ", child->id(), " already attached ");
    return false;
  }

  if (parent->parent() && parent->parent()->id() == child->id())
  {
    logError("CSceneGraph::attachNodeToNodeImpl - Attempt cyclic attaching");
    return false;
  }

  const auto pChild = child.get();

  if (parent->attachChild(std::move(child)))
    if (registerNode(pChild))
      return true;

  logError("CSceneGraph::attachNodeToNodeImpl - Can't attach node with Id: ", pChild->id());
  auto detached = parent->detachChild(pChild->id());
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