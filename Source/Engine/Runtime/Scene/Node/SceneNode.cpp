module Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;
import <cassert>;
import <ranges>;
import <memory>;

using namespace scene;

CSceneNode::CSceneNode(EntityId id, const FString& name, FUniquePtr<CSceneLeaf> content, bool isRoot)
  : m_isRootNode(isRoot),
    m_id(id),
    m_name(name)
{
  if (content)
    attachContent(std::move(content));
}

CSceneNode::CSceneNode(EntityId id, const FString& name, bool isRoot)
  : m_isRootNode(isRoot),
    m_id(id),
    m_name(name)
{
}

void CSceneNode::update() noexcept
{
  ensureWorldTransformUpToDate();
  for (const auto& child : std::views::values(m_children))
    child->update();
}

void CSceneNode::attachChild(FUniquePtr<CSceneNode> pChild)
{
  assert(pChild && "null child");
  assert(pChild->parent() == nullptr);
  assert(pChild->id() != m_id);

  const EntityId childId = pChild->id();
  CSceneNode* pRaw     = pChild.get();

  m_children.emplace(childId, std::move(pChild));
  pRaw->setParent(this);
  pRaw->setAndPropagateDirtyTransform();
}

FUniquePtr<CSceneNode> CSceneNode::detachChild(EntityId id)
{
  auto pDetachedNode = std::move(m_children.at(id));
  pDetachedNode->setParent(nullptr);
  m_children.erase(id);
  return pDetachedNode;
}

void CSceneNode::destroyChild(EntityId id)
{
  if (auto it = m_children.find(id); it != m_children.end())
  {
    auto& [nodeId, pDestroyingNode] = *it;
    pDestroyingNode->setParent(nullptr);
    m_children.erase(it);
  }
}

void CSceneNode::attachContent(FUniquePtr<CSceneLeaf> content)
{
  m_contentFlag = content->contentFlag();
  m_leaf        = std::move(content);
}

void CSceneNode::collectSubtreeIds(FVector<EntityId>& out) const
{
  out.push_back(m_id);
  for (const auto& child : std::views::values(m_children))
    child->collectSubtreeIds(out);
}

void CSceneNode::collectSubtreeCount(size_t& out) const noexcept
{
  out += 1;
  for (const auto& child : std::views::values(m_children))
    child->collectSubtreeCount(out);
}

bool CSceneNode::haveChildren() const noexcept
{
  return !m_children.empty();
}

size_t CSceneNode::childrenCount() const noexcept
{
  return m_children.size();
}

bool CSceneNode::canAttachChild(EntityId id) const
{
  return !m_children.contains(id);
}

bool CSceneNode::canDetachChild(EntityId id) const
{
  return m_children.contains(id);
}

FVector<EntityId> CSceneNode::subtreeIds() const
{
  FVector<EntityId> res;
  res.reserve(subtreeCount());
  collectSubtreeIds(res);
  return res;
}

size_t CSceneNode::subtreeCount() const noexcept
{
  size_t res = 0;
  collectSubtreeCount(res);
  return res;
}

const CSceneNode* CSceneNode::child(EntityId id) const
{
  if (auto it = m_children.find(id); it != m_children.end())
    return it->second.get();
  return nullptr;
}

CSceneNode* CSceneNode::child(EntityId id)
{
  if (auto it = m_children.find(id); it != m_children.end())
    return it->second.get();
  return nullptr;
}

const NodeChildrenFlatMap& CSceneNode::children() const noexcept
{
  return m_children;
}

NodeChildrenFlatMap& CSceneNode::children() noexcept
{
  return m_children;
}

FVector<CSceneNode*> CSceneNode::childrenRaw()
{
  if (m_children.empty())
    return {};
  FVector<CSceneNode*> children;
  children.reserve(m_children.size());
  for (const auto& child : std::views::values(m_children))
    children.push_back(child.get());
  return children;
}

FVector<const CSceneNode*> CSceneNode::childrenRaw() const
{
  if (m_children.empty())
    return {};
  FVector<const CSceneNode*> children;
  children.reserve(m_children.size());
  for (const auto& child : std::views::values(m_children))
    children.push_back(child.get());
  return children;
}

auto CSceneNode::childrenView() const
{
  return std::views::values(m_children)
         | std::views::transform([](auto& up) { return up.get(); });
}

std::string_view CSceneNode::name() const noexcept
{
  return std::string_view{m_name.data(), m_name.size()};
}

bool CSceneNode::isDirty() const noexcept
{
  return m_transformIsDirty;
}

bool CSceneNode::isRootNode() const noexcept
{
  return m_isRootNode;
}

const CSceneLeaf* CSceneNode::content() const noexcept
{
  if (m_leaf)
    return m_leaf.get();
  return nullptr;
}

ESceneContentFlag CSceneNode::contentFlag() const noexcept
{
  return m_contentFlag;
}

EntityId CSceneNode::id() const noexcept
{
  return m_id;
}

const CSceneNode* CSceneNode::parent() const noexcept
{
  return m_parent;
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

const Transform& CSceneNode::getLocalTransform() const noexcept
{
  return m_localTransform;
}

Vec3 CSceneNode::getLocalTranslation() const noexcept
{
  return m_localTransform.getTranslation();
}

Quat CSceneNode::getLocalRotation() const noexcept
{
  return m_localTransform.getRotation();
}

Vec3 CSceneNode::getLocalScale() const noexcept
{
  return m_localTransform.getScale();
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

void CSceneNode::addWorldTranslation(const Vec3& deltaTrans)
{
  setWorldTranslation(m_worldTransform.getTranslation() + deltaTrans);
}

void CSceneNode::addWorldRotation(const Quat& deltaRot)
{
  setWorldRotation(m_worldTransform.getRotation() * deltaRot);
}

void CSceneNode::addWorldScale(const Vec3& deltaScale)
{
  setWorldScale(m_worldTransform.getScale() + deltaScale);
}

const Transform& CSceneNode::getWorldTransform() const noexcept
{
  return m_worldTransform;
}

Vec3 CSceneNode::getWorldTranslation() const noexcept
{
  return m_worldTransform.getTranslation();
}

Quat CSceneNode::getWorldRotation() const noexcept
{
  return m_worldTransform.getRotation();
}

Vec3 CSceneNode::getWorldScale() const noexcept
{
  return m_worldTransform.getScale();
}

const Matrix& CSceneNode::getWorldMatrix() const noexcept
{
  return m_worldTransformMatrix;
}

Vec3 CSceneNode::forwardVector() const noexcept
{
  return m_worldTransform.forwardVector();
}

Vec3 CSceneNode::backwardVector() const noexcept
{
  return m_worldTransform.backwardVector();
}

Vec3 CSceneNode::rightVector() const noexcept
{
  return m_worldTransform.rightVector();
}

Vec3 CSceneNode::leftVector() const noexcept
{
  return m_worldTransform.leftVector();
}

Vec3 CSceneNode::upVector() const noexcept
{
  return m_worldTransform.upVector();
}

Vec3 CSceneNode::downVector() const noexcept
{
  return m_worldTransform.downVector();
}

Vec3 CSceneNode::localForwardVector() const noexcept
{
  return m_localTransform.forwardVector();
}

Vec3 CSceneNode::localBackwardVector() const noexcept
{
  return m_localTransform.backwardVector();
}

Vec3 CSceneNode::localRightVector() const noexcept
{
  return m_localTransform.rightVector();
}

Vec3 CSceneNode::localLeftVector() const noexcept
{
  return m_localTransform.leftVector();
}

Vec3 CSceneNode::localUpVector() const noexcept
{
  return m_localTransform.upVector();
}

Vec3 CSceneNode::localDownVector() const noexcept
{
  return m_localTransform.downVector();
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

void CSceneNode::setParent(const CSceneNode* parent) noexcept
{
  m_parent = parent;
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