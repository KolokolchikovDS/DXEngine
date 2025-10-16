module Engine.Runtime.Scene.Node;
import <cassert>;

using namespace scene;

CSceneNode::CSceneNode(NodeId id, const FString& name, FUniquePtr<CSceneLeaf> content, bool isRoot)
  : m_isRootNode(isRoot),
    m_id(id),
    m_name(name)
{
  if (content)
    attachContent(std::move(content));
  else
    logError("CSceneNode::attachContent - Try attach nullptr content to Node Id: ", m_id);
}

void CSceneNode::update() noexcept
{
  ensureWorldTransformUpToDate();
  for (const auto& child : std::views::values(m_children))
    child->update();
}

bool CSceneNode::attachChild(FUniquePtr<CSceneNode> pChild)
{
  if (!pChild)
    return false;

  const auto id = pChild->id();

  auto [it, inserted] = m_children.emplace(id, std::move(pChild));
  assert(inserted);
  auto& childPtr = it->second;
  childPtr->setParent(this);
  childPtr->setAndPropagateDirtyTransform();
  return true;
}

FUniquePtr<CSceneNode> CSceneNode::detachChild(NodeId id)
{
  if (m_children.contains(id))
  {
    auto child = std::move(m_children.at(id));
    child->setParent(nullptr);
    m_children.erase(id);
    return child;
  }
  return nullptr;
}

void CSceneNode::destroyChild(NodeId id)
{
  if (auto it = m_children.find(id); it != m_children.end())
  {
    it->second->setParent(nullptr);
    m_children.erase(it);
  }
}

void CSceneNode::attachContent(FUniquePtr<CSceneLeaf> content)
{
  m_contentFlag = content->contentFlag();
  m_leaf        = std::move(content);
}

FUniquePtr<CSceneLeaf> CSceneNode::detachContent()
{
  m_contentFlag = ESceneContentFlag::None;
  auto pLeaf    = FUniquePtr<CSceneLeaf>{m_leaf.release()};
  return pLeaf;
}

bool CSceneNode::haveChildren() const noexcept
{
  return !m_children.empty();
}

size_t CSceneNode::childrenCount() const noexcept
{
  return m_children.size();
}

const CSceneNode* CSceneNode::getChild(NodeId id) const
{
  if (m_children.contains(id))
    return m_children.at(id).get();
  return nullptr;
}

CSceneNode* CSceneNode::getChild(NodeId id)
{
  if (m_children.contains(id))
    return m_children.at(id).get();
  return nullptr;
}

FVector<CSceneNode*> CSceneNode::getChildren()
{
  if (m_children.empty())
    return {};
  FVector<CSceneNode*> children;
  children.reserve(m_children.size());
  for (const auto& child : std::views::values(m_children))
    children.push_back(child.get());
  return children;
}

const CSceneLeaf* CSceneNode::content() const noexcept
{
  if (m_leaf)
    return m_leaf.get();
  return nullptr;
}

void CSceneNode::setLocalTransform(const Transform& trans) noexcept
{
  m_localTransform = trans;
  setAndPropagateDirtyTransform();
}

void CSceneNode::setLocalTranslation(const Vec3& pos) noexcept
{
  m_localTransform.setTranslation(pos);
  setAndPropagateDirtyTransform();
}

void CSceneNode::setLocalRotation(const Quat& rot) noexcept
{
  m_localTransform.setRotation(rot);
  setAndPropagateDirtyTransform();
}

void CSceneNode::setLocalScale(const Vec3& scale) noexcept
{
  m_localTransform.setScale(scale);
  setAndPropagateDirtyTransform();
}

void CSceneNode::addLocalTranslation(const Vec3& pos) noexcept
{
  m_localTransform.addTranslation(pos);
  setAndPropagateDirtyTransform();
}

void CSceneNode::addLocalRotation(const Quat& rot) noexcept
{
  m_localTransform.addRotation(rot);
  setAndPropagateDirtyTransform();
}

void CSceneNode::addLocalScale(const Vec3& scale) noexcept
{
  m_localTransform.addScale(scale);
  setAndPropagateDirtyTransform();
}

void CSceneNode::resetLocalTransform() noexcept
{
  m_localTransform.reset();
  setAndPropagateDirtyTransform();
}

void CSceneNode::resetLocalTranslation() noexcept
{
  m_localTransform.resetTranslation();
  setAndPropagateDirtyTransform();
}

void CSceneNode::resetLocalRotation() noexcept
{
  m_localTransform.resetRotation();
  setAndPropagateDirtyTransform();
}

void CSceneNode::resetLocalScale() noexcept
{
  m_localTransform.resetScale();
  setAndPropagateDirtyTransform();
}

void CSceneNode::setWorldTransform(const Transform& newTransform)
{
  assert(!m_transformIsDirty && "Node world/state must be up-to-date before setWorld*");
  if (m_parent)
  {
    assert(!m_parent->m_transformIsDirty);
    const Matrix parentW = m_parent->getWorldMatrix();
    if (const auto oParentInverseMatrix = parentW.inverse(); oParentInverseMatrix.has_value())
      m_localTransform                  = Transform{newTransform.worldMatrix() * oParentInverseMatrix.value()};
    else
    {
      logWarning("CSceneNode::setWorldTransform - Parent world matrix is non-invertible. Applied world as local. Node name: ", m_name);
      m_localTransform = newTransform;
    }
  }
  else
    m_localTransform = newTransform;

  setAndPropagateDirtyTransform();
}

void CSceneNode::setWorldTranslation(const Vec3& newTranslation)
{
  const auto currWorldTransform = getWorldTransform();
  const Transform wNew{newTranslation, currWorldTransform.getRotation(), currWorldTransform.getScale()};
  setWorldTransform(wNew);
}

void CSceneNode::setWorldRotation(const Quat& newRotation)
{
  const auto currWorldTransform = getWorldTransform();
  const Transform newWorldTransform{currWorldTransform.getTranslation(), newRotation, currWorldTransform.getScale()};
  setWorldTransform(newWorldTransform);
}

void CSceneNode::setWorldScale(const Vec3& newScale)
{
  const auto currWorldTransform = getWorldTransform();
  const Transform newWorldTransform{currWorldTransform.getTranslation(), currWorldTransform.getRotation(), newScale};
  setWorldTransform(newWorldTransform);
}

void CSceneNode::propagateDirtyTransform() noexcept
{
  for (const auto& pChild : std::views::values(m_children))
    pChild->setAndPropagateDirtyTransform();
}

void CSceneNode::updateWorldTransform() noexcept
{
  if (m_parent)
    m_worldTransformMatrix = m_localTransform.worldMatrix() * m_parent->getWorldMatrix();
  else
    m_worldTransformMatrix = m_localTransform.worldMatrix();

  m_worldTransform   = Transform{m_worldTransformMatrix};
  m_transformIsDirty = false;
}

void CSceneNode::setAndPropagateDirtyTransform() noexcept
{
  m_transformIsDirty = true;
  propagateDirtyTransform();
}

void CSceneNode::ensureWorldTransformUpToDate() noexcept
{
  if (m_transformIsDirty)
    updateWorldTransform();
}