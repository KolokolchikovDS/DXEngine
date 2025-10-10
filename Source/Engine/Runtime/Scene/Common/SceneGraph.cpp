module Engine.Runtime.SceneGraph;
import :Leaf;
import Engine.Foundation.Logger;
import <cassert>;
#include <memory>

void scene::CSceneGraph::update() noexcept
{
  assert(m_root);
  m_root->update();
}

bool scene::CSceneGraph::attachRoot(FUniquePtr<CSceneNode> pRoot)
{
  if (m_root)
    return false;

  if (!pRoot || !pRoot->isRootNode())
  {
    logError("CSceneGraph::attachRoot - pRoot is nullptr or is not RootNode");
    return false;
  }

  m_root = std::move(pRoot);
  if (auto [regIt, res] = m_nodeRegistry.try_emplace(m_root->id(), m_root.get()); res)
    return true;

  m_root = nullptr;
  logError("CSceneGraph::attachRoot - Attach root failed");
  return false;
}

bool scene::CSceneGraph::attachNodeToRoot(FUniquePtr<CSceneNode> pNode)
{
  assert(m_root);
  return attachNodeToNodeImpl(std::move(pNode), m_root.get());
}

bool scene::CSceneGraph::attachNodeToNode(FUniquePtr<CSceneNode> pNode, NodeId idDest)
{
  assert(pNode && m_root);

  auto destIt = m_nodeRegistry.find(idDest);
  if (destIt == m_nodeRegistry.end())
  {
    logError("CSceneGraph::attachNodeToNode - Destination Node with Id: ", idDest, " not found.");
    return false;
  }

  return attachNodeToNodeImpl(std::move(pNode), destIt->second);
}

FUniquePtr<scene::CSceneNode> scene::CSceneGraph::detachNode(NodeId pNode)
{
  if (auto it = m_nodeRegistry.find(pNode); it != m_nodeRegistry.end())
  {
    if (!validateDetachNode(it->second))
      return nullptr;

    unregisterSubTreeNodeContent(it->second);
    const auto parentId = it->second->parent()->id();
    auto parent         = m_nodeRegistry.at(parentId);
    return parent->detachChild(pNode);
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

bool scene::CSceneGraph::registerNode(CSceneNode* pNode)
{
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
  if (pNode->childrenCount() > 0)
  {
    auto children = pNode->getChildren();
    for (const auto& child : children)
      unregisterSubTreeNodeContent(child);
  }
  unregisterContent(pNode);
  m_nodeRegistry.erase(pNode->id());
}