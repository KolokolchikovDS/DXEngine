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
    void setLocalPosition(const Vec3& pos) noexcept;
    void setLocalRotation(const Quat& rot) noexcept;
    void setLocalScale(const Vec3& scale) noexcept;
    const Transform& getLocalTransform() const noexcept;
    const Vec3& getLocalPosition() const noexcept;
    const Quat& getLocalRotation() const noexcept;
    const Vec3& getLocalScale() const noexcept;
    
    void setVelocity(const Vec3& velocity) noexcept;
    const Vec3& getVelocity() const noexcept;

    
    
  private:
    CSceneNode* m_parent = nullptr;
    FVector<CSceneNode> m_children;
    FUniquePtr<CSceneLeaf> m_leaf = nullptr;
    ESceneContentFlags m_leafContent = ESceneContentFlags::None;

    Matrix m_worldMatrix;
    Transform m_worldTransform;
    Transform m_localTransform;
    
    Vec3 m_velocity;

    
    

  };

  void CSceneNode::setLocalTransform(const Transform& trans) noexcept
  {
    m_localTransform = trans;
  }
  void CSceneNode::setLocalPosition(const Vec3& pos) noexcept
  {
    m_localTransform.setLocation(pos);
  }
  void CSceneNode::setLocalRotation(const Quat& rot) noexcept
  {
    m_localTransform.setRotation(rot);
  }
  void CSceneNode::setLocalScale(const Vec3& scale) noexcept
  {
    m_localTransform.setScale(scale);
  }
  const Transform& CSceneNode::getLocalTransform() const noexcept
  {
    return m_localTransform;
  }
  const Vec3& CSceneNode::getLocalPosition() const noexcept
  {
    return m_localTransform.getLocation();
  }
  const Quat& CSceneNode::getLocalRotation() const noexcept
  {
    return m_localTransform.getRotation();
  }
  const Vec3& CSceneNode::getLocalScale() const noexcept
  {
    return m_localTransform.getScale();
  }

  void CSceneNode::setVelocity(const Vec3& velocity) noexcept
  {
    m_velocity = velocity;
  }
  const Vec3& CSceneNode::getVelocity() const noexcept
  {
    return m_velocity;
  }
}