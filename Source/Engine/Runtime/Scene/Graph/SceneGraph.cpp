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
  if (!pNode || m_root)
    return false;

  if (!validateAttachingNode(pNode.get(), m_root->id()))
    return false;

  attachNodeToNodeImpl(std::move(pNode), m_root.get());
  return true;
}

bool scene::CSceneGraph::attachNodeToNode(FUniquePtr<CSceneNode> pNode, NodeId idParent)
{
  if (!pNode || m_root)
    return false;
  
  if (!validateAttachingNode(pNode.get(), idParent))
    return false;
  
  attachNodeToNodeImpl(std::move(pNode), m_registry->getRegisteredNode(idParent));
  return true;
}

FUniquePtr<scene::CSceneNode> scene::CSceneGraph::detachNode(NodeId)
{
  // if (auto it = m_nodeRegistry.find(id); it != m_nodeRegistry.end())
  // {
  //   auto [key, pNode] = *it;
  //   if (!validateDetachingNode(pNode))
  //     return nullptr;
  //
  //   unregisterSubTreeNodeContent(pNode);
  //   const auto parentId = pNode->parent()->id();
  //   auto pParent        = m_nodeRegistry.at(parentId);
  //   return pParent->detachChild(id);
  // }
  return nullptr;
}

void scene::CSceneGraph::destroySceneGraph()
{
  m_root.reset();
}

void scene::CSceneGraph::createRoot()
{
  m_root = makeUniquePtr<CSceneNode>(c_rootId, "RootNode", makeUniquePtr<CSceneLeaf>("RootContent"), true);
  assert(m_root);
  // m_nodeRegistry.emplace(m_root->id(), m_root.get());
  // m_emptyNodes.emplace(m_root->id(), m_root.get());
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

  if (pRegisteredParent->parent() && pRegisteredParent->parent()->id() == pChild->id())
  {
    logError("Attempt cyclic attaching");
    return false;
  }

  

  return m_registry->validateRegistry(*pChild);
}

bool scene::CSceneGraph::validateDetachingNode(const CSceneNode* pNode) const
{
  const auto id = pNode->id();

  // if (!m_nodeRegistry.contains(id))
  // {
  //   logError(" Node Id: ", id, " not registered");
  //   return false;
  // }

  if (id == m_root->id())
  {
    logError(" Attempt to detach root node ");
    return false;
  }

  if (!pNode->parent())
  {
    logError("Node has no parent");
    return false;
  }

  // if (!m_nodeRegistry.contains(pNode->parent()->id()))
  // {
  //   logError("Parent node does not registry in m_nodeRegistry");
  //   return false;
  // }

  // switch (pNode->contentFlag())
  // {
  // case ESceneContentFlag::Mesh:
  //   if (!m_meshes.contains(id))
  //   {
  //     logError("StaticMesh Id: ", id, " not registered");
  //     return false;
  //   }
  //   break;
  // case ESceneContentFlag::Camera:
  //   if (!m_cameras.contains(pNode->id()))
  //   {
  //     logError("Camera Id: ", id, " not registered");
  //     return false;
  //   }
  //   break;
  // case ESceneContentFlag::Light:
  //   if (!m_lights.contains(pNode->id()))
  //   {
  //     logError("Light Id: ", id, " not registered");
  //     return false;
  //   }
  //   break;
  // case ESceneContentFlag::None:
  //   if (!m_emptyNodes.contains(pNode->id()))
  //   {
  //     logError("Empty Node Id: ", id, " not registered");
  //     return false;
  //   }
  //   break;
  // }
  return true;
}

void scene::CSceneGraph::attachNodeToNodeImpl(FUniquePtr<CSceneNode> pChildUnique, CSceneNode* pParent)
{
  m_registry->registerNode(pChildUnique.get());
  pParent->attachChild(std::move(pChildUnique));
}