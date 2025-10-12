export module Engine.Runtime.SceneGraph:Node;
import :Leaf;
import Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import <cassert>;
import <ranges>;
import <functional>;


namespace scene
{
  export class CSceneNode
  {
  public:
    CSceneNode(NodeId id, const FString& name, FUniquePtr<CSceneLeaf> content, bool isRoot = false)
      : m_isRootNode(isRoot),
        m_id(id),
        m_name(name)
    {
      if (content)
        attachContent(std::move(content));
      else
        logError("CSceneNode::attachContent - Try attach nullptr content to Node Id: ", m_id);
    }

    ~CSceneNode()                                = default;
    CSceneNode(const CSceneNode&)                = delete;
    CSceneNode& operator=(const CSceneNode&)     = delete;
    CSceneNode(CSceneNode&&) noexcept            = delete;
    CSceneNode& operator=(CSceneNode&&) noexcept = delete;

    void update() noexcept;

    bool attachChild(FUniquePtr<CSceneNode>);
    [[nodiscard]] FUniquePtr<CSceneNode> detachChild(NodeId);
    void destroyChild(NodeId);

    const CSceneLeaf* content() const noexcept;
    ESceneContentFlag contentFlag() const noexcept { return m_contentFlag; }

    NodeId id() const noexcept { return m_id; }

    const CSceneNode* parent() const noexcept { return m_parent; }
    bool haveChildren() const noexcept { return !m_children.empty(); }
    size_t childrenCount() const noexcept { return m_children.size(); }
    const CSceneNode* getChild(NodeId) const;
    CSceneNode* getChild(NodeId);
    FVector<CSceneNode*> getChildren();
    void editChildren(std::function<void(CSceneNode*)> func);

    const FString& name() const noexcept { return m_name; }

    bool isDirty() const noexcept { return m_transformIsDirty; }
    bool isRootNode() const noexcept { return m_isRootNode; }

    void setLocalTransform(const Transform&) noexcept;
    void setLocalTranslation(const Vec3&) noexcept;
    void setLocalRotation(const Quat&) noexcept;
    void setLocalScale(const Vec3&) noexcept;
    void addLocalTranslation(const Vec3&) noexcept;
    void addLocalRotation(const Quat&) noexcept;
    void addLocalScale(const Vec3&) noexcept;

    const Transform& getLocalTransform() const noexcept { return m_localTransform; }
    Vec3 getLocalTranslation() const noexcept { return m_localTransform.getTranslation(); }
    Quat getLocalRotation() const noexcept { return m_localTransform.getRotation(); }
    Vec3 getLocalScale() const noexcept { return m_localTransform.getScale(); }
    void resetLocalTransform() noexcept;
    void resetLocalTranslation() noexcept;
    void resetLocalRotation() noexcept;
    void resetLocalScale() noexcept;

    void setWorldTransform(const Transform&);
    void setWorldTranslation(const Vec3&);
    void setWorldRotation(const Quat&);
    void setWorldScale(const Vec3&);
    void addWorldTranslation(const Vec3& deltaTrans) { setWorldTranslation(m_worldTransform.getTranslation() + deltaTrans); }
    void addWorldRotation(const Quat& deltaRot) { setWorldRotation(m_worldTransform.getRotation() * deltaRot); }
    void addWorldScale(const Vec3& deltaScale) { setWorldScale(m_worldTransform.getScale() + deltaScale); }

    const Transform& getWorldTransform() const noexcept { return m_worldTransform; }
    Vec3 getWorldTranslation() const noexcept { return m_worldTransform.getTranslation(); }
    Quat getWorldRotation() const noexcept { return m_worldTransform.getRotation(); }
    Vec3 getWorldScale() const noexcept { return m_worldTransform.getScale(); }
    const Matrix& getWorldMatrix() const noexcept { return m_worldTransformMatrix; }

    Vec3 forwardVector() const noexcept { return m_worldTransform.forwardVector(); }
    Vec3 backwardVector() const noexcept { return m_worldTransform.backwardVector(); }
    Vec3 rightVector() const noexcept { return m_worldTransform.rightVector(); }
    Vec3 leftVector() const noexcept { return m_worldTransform.leftVector(); }
    Vec3 upVector() const noexcept { return m_worldTransform.upVector(); }
    Vec3 downVector() const noexcept { return m_worldTransform.downVector(); }

    Vec3 localForwardVector() const noexcept { return m_localTransform.forwardVector(); }
    Vec3 localBackwardVector() const noexcept { return m_localTransform.backwardVector(); }
    Vec3 localRightVector() const noexcept { return m_localTransform.rightVector(); }
    Vec3 localLeftVector() const noexcept { return m_localTransform.leftVector(); }
    Vec3 localUpVector() const noexcept { return m_localTransform.upVector(); }
    Vec3 localDownVector() const noexcept { return m_localTransform.downVector(); }

    void setAndPropagateDirtyTransform() noexcept;

  private:
    void propagateDirtyTransform() noexcept;
    void ensureWorldTransformUpToDate() noexcept;
    void updateWorldTransform() noexcept;
    void setParent(const CSceneNode* parent) noexcept { m_parent = parent; }

    void attachContent(FUniquePtr<CSceneLeaf>);
    [[nodiscard]] FUniquePtr<CSceneLeaf> detachContent();

    Transform m_worldTransform{};
    Transform m_localTransform{};
    Matrix m_worldTransformMatrix{};
    bool m_transformIsDirty         = true;
    bool m_isRootNode               = false;
    ESceneContentFlag m_contentFlag = ESceneContentFlag::None;
    NodeId m_id                     = 0;

    FString m_name;
    const CSceneNode* m_parent = nullptr;
    FHashFlatMap<NodeId, FUniquePtr<CSceneNode>> m_children;

    FUniquePtr<CSceneLeaf> m_leaf = nullptr;
  };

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

    assert(pChild.get() != this);
    assert(pChild->parent() == nullptr && "Attach only orphans");

    const auto id = pChild->id();
    if (m_children.contains(id))
    {
      logWarning("CSceneNode::attachChild - Child with id already exists. Node: ", m_name, " child id: ", id);
      return false;
    }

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
      assert(m_children.at(id)->parent() == this);
      assert(m_children.at(id).get() != this);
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

  void CSceneNode::editChildren(std::function<void(CSceneNode*)> func)
  {
    for (auto pChild : getChildren())
      func(pChild);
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
    for (const auto& child : std::views::values(m_children))
      child->setAndPropagateDirtyTransform();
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
}