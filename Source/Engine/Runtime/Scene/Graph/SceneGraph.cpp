module Engine.Runtime.Scene.Graph;
import :Registry;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import Engine.Runtime.IdGenerator;
import <cassert>;
import <memory>;

scene::CSceneGraph::CSceneGraph()
{
  m_registry = makeUniquePtr<CSceneRegistry>();
  createRoot();
}

void scene::CSceneGraph::update() noexcept
{
  if (m_root)
    m_root->update();
}

bool scene::CSceneGraph::attachNodeToRoot(FUniquePtr<CSceneNode> pNode)
{
  if (!m_root)
  {
    logError("Attempt to attach to null root");
    return false;
  }
  return attachNodeToNode(std::move(pNode), m_root->id());
}

bool scene::CSceneGraph::attachNodeToNode(FUniquePtr<CSceneNode> pNode, NodeId parentId)
{
  if (!pNode || !m_root)
    return false;

  if (!validateAttachingNode(pNode.get(), parentId))
    return false;

  attachNodeToNodeImpl(std::move(pNode), m_registry->getRegisteredNode(parentId));
  return true;
}

FUniquePtr<scene::CSceneNode> scene::CSceneGraph::detachNode(NodeId id)
{
  if (!validateDetachingNode(id))
    return nullptr;
  return detachNodeImpl(id);
}

void scene::CSceneGraph::destroySceneGraph()
{
  m_registry->clear();
  if (m_root)
    m_root.reset();
}

scene::CSceneGraph::SceneNodeConstCont scene::CSceneGraph::getAllNodes() const noexcept
{
  return m_registry->getAllNodes();
}

scene::CSceneGraph::SceneNodeConstCont scene::CSceneGraph::getMeshes() const noexcept
{
  return m_registry->getMeshes();
}

scene::CSceneGraph::SceneNodeConstCont scene::CSceneGraph::getCameras() const noexcept
{
  return m_registry->getCameras();
}

scene::CSceneGraph::SceneNodeConstCont scene::CSceneGraph::getLights() const noexcept
{
  return m_registry->getLights();
}

void scene::CSceneGraph::createRoot()
{
  m_root = makeUniquePtr<CSceneNode>(c_rootId, "RootNode", makeUniquePtr<CSceneLeaf>("RootContent"), true);
  if (m_root)
    if (m_registry->validateRegistryNode(*m_root))
      m_registry->registerNode(*m_root);
    else
    {
      logFatal("Can't registry root scene node");
      m_root.reset();
    }
}

bool scene::CSceneGraph::validateAttachingNode(const CSceneNode* pChild, NodeId idParent) const
{
  if (!pChild)
  {
    logError("Attempt to attaching  is nullptr Node");
    return false;
  }

  if (pChild->parent())
  {
    logError(" Child ID: ", pChild->id(), " already attached to parent");
    return false;
  }

  const auto pRegisteredParent = m_registry->getRegisteredNode(idParent);

  if (!pRegisteredParent)
  {
    logError("Destination Node to attaching with Id: ", idParent, " not found.");
    return false;
  }

  const auto parentId = pRegisteredParent->id();

  if (parentId == pChild->id())
  {
    logError("Attempt cyclic attaching");
    return false;
  }

  if (!pRegisteredParent->canAttachChild(pChild->id()))
  {
    logError("Can't attach child to ", pRegisteredParent->name(), " Child Id:", pChild->id());
    return false;
  }

  for (const auto id : pChild->subtreeIds())
    if (id == parentId)
    {
      logError("Cyclic attach");
      return false;
    }
  
  if (!m_registry->validateRegistryNode(*pChild))
  {
    logError("Can't registry node Id: ", pChild->id());
    return false;
  }

  return true;
}

bool scene::CSceneGraph::validateDetachingNode(NodeId id) const
{
  if (id == m_root->id())
  {
    logError(" Attempt to detach root node ");
    return false;
  }

  const auto pDetachingNode = m_registry->getRegisteredNode(id);

  if (!pDetachingNode)
  {
    logError("Attempt to detach unregistered node ", id);
    return false;
  }

  if (pDetachingNode->id() != id)
  {
    logError("Id: ", pDetachingNode->id(), " is not ", id);
    return false;
  }

  if (!pDetachingNode->parent())
  {
    logError("Node Id:", id, " has no parent");
    return false;
  }

  const auto pParent = m_registry->getRegisteredNode(pDetachingNode->parent()->id());

  if (!pParent)
  {
    logError("Parent of defacing node Id: ", id, " not registered");
    return false;
  }

  if (!pParent->canDetachChild(id))
  {
    logError("Parent Id: ", pParent->id(), " does not own Node id: ", id);
    return false;
  }

  if (!m_registry->validateUnregisterNode(*pDetachingNode))
  {
    logError("Can't unregister node Id: ", id);
    return false;
  }

  return true;
}

void scene::CSceneGraph::attachNodeToNodeImpl(FUniquePtr<CSceneNode> pChildUnique, CSceneNode* pParent)
{
  m_registry->registerNode(*pChildUnique);
  pParent->attachChild(std::move(pChildUnique));
}

FUniquePtr<scene::CSceneNode> scene::CSceneGraph::detachNodeImpl(NodeId id)
{
  auto pDetachingNode = m_registry->getRegisteredNode(id);
  auto pParentNode    = m_registry->getRegisteredNode(pDetachingNode->parent()->id());
  assert(pParentNode && pDetachingNode);
  m_registry->unregisterNode(*pDetachingNode);
  return pParentNode->detachChild(id);
}