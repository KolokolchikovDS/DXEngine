export module Engine.Runtime.GameObject.TransformComponent;

import Engine.Runtime.Gameplay.Systems.Transform;

import Engine.Foundation.Math;
import Engine.Foundation.ObjectId;
import Engine.Foundation.InstanceId;

namespace gameplay
{
  export class CTransformComponent
  {
  public:
    explicit CTransformComponent(
        gameplay::CTransformSystem* transSys,
        const Transform& transform)
      : m_transformSystem{transSys}
    {
      m_instanceId = m_transformSystem->attachObject(transform);
    }

    CTransformComponent(const CTransformComponent&)            = delete;
    CTransformComponent& operator=(const CTransformComponent&) = delete;

    CTransformComponent(CTransformComponent&& rhs) noexcept
      : m_transformSystem{rhs.m_transformSystem},
        m_instanceId{rhs.m_instanceId}
    {
      rhs.m_transformSystem = nullptr;
      m_instanceId          = core::CInstanceId::invalid();
    }

    CTransformComponent& operator=(CTransformComponent&& rhs) noexcept
    {
      if (this != &rhs)
      {
        if (isValid())
          m_transformSystem->detachObject(m_instanceId);

        m_transformSystem     = rhs.m_transformSystem;
        rhs.m_transformSystem = nullptr;
      }
      return *this;
    }

    ~CTransformComponent()
    {
      m_transformSystem->detachObject(m_instanceId);
    }

    core::CInstanceId instanceId() const { return m_instanceId; }

    Transform transform() const { return m_transformSystem->objectTransform(m_instanceId); }

    void addVelocity(Vec3 vel)
    {
      m_transformSystem->addObjectVelocity(m_instanceId, std::move(vel));
    }

    void addAngularVelocity(Rot angularVel)
    {
      m_transformSystem->addObjectAngularVelocity(m_instanceId, std::move(angularVel));
    }

    void setPosition( Vec3 pos)
    {
      m_transformSystem->setObjectPosition(m_instanceId, std::move(pos));
    }

    void setRotation(Quat rotation)
    {
      m_transformSystem->setObjectRotation(m_instanceId, std::move(rotation));
    }

    void setScale(Vec3 scale)
    {
      m_transformSystem->setObjectScale(m_instanceId, std::move(scale));
    }

  private:
    bool isValid() const
    {
      return m_transformSystem != nullptr && m_instanceId != core::CInstanceId::invalid();
    }


    gameplay::CTransformSystem* m_transformSystem;
    core::CInstanceId m_instanceId;
  };
}