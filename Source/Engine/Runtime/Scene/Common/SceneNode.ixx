export module Engine.Runtime.SceneGraph:Node;
import :Leaf;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
#include <vector>


namespace scene
{
  export class CSceneNode
  {
  public:
    CSceneNode() = default;

    void setLocalTransform(const Transform& trans) noexcept;
    void setLocalTranslation(const Vec3& pos) noexcept;
    void setLocalRotation(const Quat& rot) noexcept;
    void setLocalScale(const Vec3& scale) noexcept;
    void addLocalTranslation(const Vec3& pos) noexcept;
    void addLocalRotation(const Quat& rot) noexcept;
    void addLocalScale(const Vec3& scale) noexcept;
    Transform getLocalTransform() const noexcept;
    Vec3 getLocalTranslation() const noexcept;
    Quat getLocalRotation() const noexcept;
    Vec3 getLocalScale() const noexcept;
    void resetLocalTransform() noexcept;
    void resetLocalTranslation() noexcept;
    void resetLocalRotation() noexcept;
    void resetLocalScale() noexcept;

    void setVelocity(const Vec3& velocity) noexcept;
    const Vec3& getVelocity() const noexcept;

    void setWorldTransform(const Transform& newTransform) noexcept;
    void setWorldTranslation(const Vec3& newTranslation) noexcept;
    void setWorldRotation(const Quat& newRotation) noexcept;
    void setWorldScale(const Vec3& newScale) noexcept;
    void addWorldTranslation(const Vec3& deltaTrans) noexcept;
    void addWorldRotation(const Quat& deltaRot) noexcept;
    void addWorldScale(const Vec3& deltaScale) noexcept;
    Transform getWorldTransform() noexcept;
    Vec3 getWorldTranslation()  noexcept;
    Quat getWorldRotation()  noexcept;
    Vec3 getWorldScale()  noexcept;


    Vec3 forwardVector() const noexcept { return m_localTransform.forwardVector(); }
    Vec3 backwardVector() const noexcept { return m_localTransform.backwardVector(); }
    Vec3 rightVector() const noexcept { return m_localTransform.rightVector(); }
    Vec3 leftVector() const noexcept { return m_localTransform.leftVector(); }
    Vec3 upVector() const noexcept { return m_localTransform.upVector(); }
    Vec3 downVector() const noexcept { return m_localTransform.downVector(); }

    const Matrix& getWorldMatrix() noexcept;

    void setDirtyTransform() noexcept;
    void propagateDirtyTransform() noexcept;
    void setAndPropagateDirtyTransform() noexcept;
    
  private:
    void checkDirtyAndUpdateWorldTransform() noexcept;
    void updateWorldTransform() noexcept;


    Matrix m_worldTransformMatrix;
    Transform m_worldTransform;
    Transform m_localTransform;
    bool m_transformIsDirty = false;
    Vec3 m_velocity;
    
    CSceneNode* m_parent = nullptr;
    FVector<CSceneNode> m_children;
    FUniquePtr<CSceneLeaf> m_leaf    = nullptr;
    ESceneContentFlags m_leafContent = ESceneContentFlags::None;
  };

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

  Transform CSceneNode::getLocalTransform() const noexcept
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
    m_localTransform.resetLocation();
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

  void CSceneNode::setVelocity(const Vec3& velocity) noexcept
  {
    m_velocity = velocity;
  }

  const Vec3& CSceneNode::getVelocity() const noexcept
  {
    return m_velocity;
  }

  void CSceneNode::setWorldTransform(const Transform& newTransform) noexcept
  {
    if (m_parent)
    {
      const Matrix localMatrix = newTransform.worldMatrix() * m_parent->getWorldMatrix().inverseUnsafe();
      m_localTransform = Transform{localMatrix};
    }
    else
      m_localTransform = newTransform;
    
    setAndPropagateDirtyTransform();
  }

  void CSceneNode::setWorldTranslation(const Vec3& newTranslation) noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    const auto wRot   = m_worldTransform.getRotation();
    const auto wScale = m_worldTransform.getScale();
    const Transform wNew{newTranslation, wRot, wScale};
    setWorldTransform(wNew);
  }

  void CSceneNode::setWorldRotation(const Quat& newRotation) noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    const auto wPos   = m_worldTransform.getTranslation();
    const auto wScale = m_worldTransform.getScale();
    const Transform wNew{wPos, newRotation, wScale};
    setWorldTransform(wNew);
  }

  void CSceneNode::setWorldScale(const Vec3& newScale) noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    const auto wPos   = m_worldTransform.getTranslation();
    const auto wRot   = m_worldTransform.getRotation();
    const Transform wNew{wPos, wRot, newScale};
    setWorldTransform(wNew);
  }

  void CSceneNode::addWorldTranslation(const Vec3& deltaTrans) noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    setWorldTranslation(m_worldTransform.getTranslation() + deltaTrans);
  }

  void CSceneNode::addWorldRotation(const Quat& deltaRot) noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    setWorldRotation(m_worldTransform.getRotation() * deltaRot);
  }

  void CSceneNode::addWorldScale(const Vec3& deltaScale) noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    setWorldScale(m_worldTransform.getScale() + deltaScale);
  }

  Transform CSceneNode::getWorldTransform()  noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    return m_worldTransform;
  }

  Vec3 CSceneNode::getWorldTranslation()  noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    return m_worldTransform.getTranslation();
  }

  Quat CSceneNode::getWorldRotation()  noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    return m_worldTransform.getRotation();
  }

  Vec3 CSceneNode::getWorldScale()  noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    return m_worldTransform.getScale();
  }

  const Matrix& CSceneNode::getWorldMatrix() noexcept
  {
    checkDirtyAndUpdateWorldTransform();
    return m_worldTransformMatrix;
  }

  void CSceneNode::setDirtyTransform() noexcept
  {
    m_transformIsDirty = true;
  }

  void CSceneNode::propagateDirtyTransform() noexcept
  {
    if (!m_children.empty())
      for (auto& child : m_children)
        child.setAndPropagateDirtyTransform();
  }

  void CSceneNode::updateWorldTransform() noexcept
  {
    if (m_parent)
      m_worldTransformMatrix = m_localTransform.worldMatrix() * m_parent->getWorldMatrix();
    else
      m_worldTransformMatrix = m_localTransform.worldMatrix();
    m_worldTransform = Transform{m_worldTransformMatrix};
    m_transformIsDirty = false;
  }

  void CSceneNode::setAndPropagateDirtyTransform() noexcept
  {
    setDirtyTransform();
    propagateDirtyTransform();
  }

  void CSceneNode::checkDirtyAndUpdateWorldTransform() noexcept
  {
    if (m_transformIsDirty)
      updateWorldTransform();
  }
}