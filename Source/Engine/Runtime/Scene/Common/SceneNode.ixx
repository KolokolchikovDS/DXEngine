export module Engine.Runtime.SceneGraph:Node;
import :Leaf;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
#include <vector>
#include <functional>;


namespace scene
{
  export class CSceneNode
  {
  public:
    CSceneNode()                                 = default;
    virtual ~CSceneNode()                        = default;
    CSceneNode(const CSceneNode&)                = delete;
    CSceneNode& operator=(const CSceneNode&)     = delete;
    CSceneNode(CSceneNode&&) noexcept            = delete;
    CSceneNode& operator=(CSceneNode&&) noexcept = delete;


    void update() noexcept { ensureWorldTransformUpToDate(); }

    const CSceneNode* parent() const noexcept { return m_parent; }
    size_t childCount() const noexcept { return m_children.size(); }
    const CSceneNode* getChild(size_t index) const noexcept { return (index < m_children.size()) ? &m_children[index] : nullptr; }
    void editChild(std::function<void(CSceneNode*)> func);

    

    void setName(const FString& name) noexcept { m_name = name; }
    const FString& getName() const noexcept { return m_name; }

    const CSceneLeaf* getLeaf() const noexcept { return m_leaf.get(); }
    ESceneContentFlags leafContent() const noexcept { return m_leafContent; }

    void setLocalTransform(const Transform& trans) noexcept;
    void setLocalTranslation(const Vec3& pos) noexcept;
    void setLocalRotation(const Quat& rot) noexcept;
    void setLocalScale(const Vec3& scale) noexcept;
    void addLocalTranslation(const Vec3& pos) noexcept;
    void addLocalRotation(const Quat& rot) noexcept;
    void addLocalScale(const Vec3& scale) noexcept;

    const Transform& getLocalTransform() const noexcept { return m_localTransform; }
    Vec3 getLocalTranslation() const noexcept { return m_localTransform.getTranslation(); }
    Quat getLocalRotation() const noexcept { return m_localTransform.getRotation(); }
    Vec3 getLocalScale() const noexcept { return m_localTransform.getScale(); }
    void resetLocalTransform() noexcept;
    void resetLocalTranslation() noexcept;
    void resetLocalRotation() noexcept;
    void resetLocalScale() noexcept;

    void setWorldTransform(const Transform& newTransform) noexcept;
    void setWorldTranslation(const Vec3& newTranslation) noexcept;
    void setWorldRotation(const Quat& newRotation) noexcept;
    void setWorldScale(const Vec3& newScale) noexcept;
    void addWorldTranslation(const Vec3& deltaTrans) noexcept { setWorldTranslation(m_worldTransform.getTranslation() + deltaTrans); }
    void addWorldRotation(const Quat& deltaRot) noexcept { setWorldRotation(m_worldTransform.getRotation() * deltaRot); }
    void addWorldScale(const Vec3& deltaScale) noexcept { setWorldScale(m_worldTransform.getScale() + deltaScale); }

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

    void propagateDirtyTransform() noexcept;
    void setAndPropagateDirtyTransform() noexcept;

  private:
    void ensureWorldTransformUpToDate() noexcept;
    void updateWorldTransform() noexcept;


    Matrix m_worldTransformMatrix;
    Transform m_worldTransform;
    Transform m_localTransform;
    bool m_transformIsDirty = false;

    FString m_name;
    CSceneNode* m_parent = nullptr;
    FVector<CSceneNode> m_children;
    FUniquePtr<CSceneLeaf> m_leaf    = nullptr;
    ESceneContentFlags m_leafContent = ESceneContentFlags::None;
  };

  void CSceneNode::editChild(std::function<void(CSceneNode*)> func)
  {
    for (CSceneNode& child : m_children)
      func(&child);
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

  void CSceneNode::setWorldTransform(const Transform& newTransform) noexcept
  {
    if (m_parent)
    {
      const Matrix parentW = m_parent->getWorldMatrix();
      if (const auto oParentInverseMatrix = parentW.inverse(); oParentInverseMatrix.has_value())
      {
        const Matrix localM = newTransform.worldMatrix() * oParentInverseMatrix.value();
        m_localTransform    = Transform{localM};
      }
      else
      {
        logWarning("Parent world matrix is non-invertible. Applied world as local. Node name: ", m_name);
        m_localTransform = newTransform;
      }
    }
    else
      m_localTransform = newTransform;

    setAndPropagateDirtyTransform();
  }

  void CSceneNode::setWorldTranslation(const Vec3& newTranslation) noexcept
  {
    const auto currWorldTransform = getWorldTransform();
    const Transform wNew{newTranslation, currWorldTransform.getRotation(), currWorldTransform.getScale()};
    setWorldTransform(wNew);
  }

  void CSceneNode::setWorldRotation(const Quat& newRotation) noexcept
  {
    const auto currWorldTransform = getWorldTransform();
    const Transform newWorldTransform{currWorldTransform.getTranslation(), newRotation, currWorldTransform.getScale()};
    setWorldTransform(newWorldTransform);
  }

  void CSceneNode::setWorldScale(const Vec3& newScale) noexcept
  {
    const auto currWorldTransform = getWorldTransform();
    const Transform newWorldTransform{currWorldTransform.getTranslation(), currWorldTransform.getRotation(), newScale};
    setWorldTransform(newWorldTransform);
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