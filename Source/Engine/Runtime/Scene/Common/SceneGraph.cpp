module Engine.Runtime.SceneGraph;
import :Leaf;

bool scene::CSceneGraph::attachRoot(FUniquePtr<CSceneNode> pRoot)
{
  if (m_root)
    return false;
  m_root = std::move(pRoot);
  return true;
}

bool scene::CSceneGraph::attachNodeToRoote(FUniquePtr<CSceneNode> pNode)
{
  if (!m_root)
    return false;
  
  if (registerNode(pNode.get()))
    return m_root->attachChild(std::move(pNode));
  return false;
}

bool scene::CSceneGraph::attachNodeToNode(FUniquePtr<CSceneNode> pNode, NodeId idDest)
{
  if (!pNode)
    return false;

  if (auto destIt = m_nodeRegistry.find(idDest); destIt != m_nodeRegistry.end())
    if (registerNode(pNode.get()))
      return destIt->second->attachChild(std::move(pNode));
  return false;
}

bool scene::CSceneGraph::registerNode(CSceneNode* pNode)
{
  auto [regIt, res] = m_nodeRegistry.try_emplace(pNode->id(), pNode);
  if (!res)
    return false;

  switch (pNode->contentFlag())
  {
  case ESceneContentFlag::StaticMesh:
    return registerContent(m_staticMeshes, pNode, regIt);

  case ESceneContentFlag::DynamicMesh:
    return registerContent(m_dynamicMeshes, pNode, regIt);

  case ESceneContentFlag::SkeletalMesh:
    return registerContent(m_skeletalMeshes, pNode, regIt);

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