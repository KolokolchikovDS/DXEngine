export module Engine.Runtime.GameObject.TransformComponent;

import Engine.Runtime.Systems.Transform;

import Engine.Foundation.Math;
import Engine.Foundation.ObjectId;
import Engine.Foundation.InstanceId;

namespace object
{
  export class CTransformComponent
  {
  public:
    explicit CTransformComponent(
        sys::CTransformSystem* transSys,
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
      m_instanceId          = core::CInstanceId::invalidId();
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

    void addObjectVelocity(Vec3 vel)
    {
      m_transformSystem->addObjectVelocity(m_instanceId, std::move(vel));
    }

    void addObjectAngularVelocity(Quat angularVel)
    {
      m_transformSystem->addObjectAngularVelocity(m_instanceId, std::move(angularVel));
    }

  private:
    bool isValid() const
    {
      return m_transformSystem != nullptr && m_instanceId != core::CInstanceId::invalidId();
    }


    sys::CTransformSystem* m_transformSystem;
    core::CInstanceId m_instanceId;
  };
}