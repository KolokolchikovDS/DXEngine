module Engine.Runtime.GameObject.TransformComp;


object::CTransformComp::CTransformComp(EntityId ownerId, sys::CTransformSystem& transSys, const Vec3& pos, const Rot& rot, const Vec3& scale)
  : m_ownerId(ownerId),
    m_transformSystem{&transSys}
{
  attachToSystem(pos, rot, scale);
}

object::CTransformComp::~CTransformComp()
{
  detachFromSystem();
}

Vec3 object::CTransformComp::position() const
{
  return m_transformSystem->position(m_ownerId);
}

Rot object::CTransformComp::rotation() const
{
  return m_transformSystem->rotation(m_ownerId);
}

Quat object::CTransformComp::rotationQuat() const
{
  return m_transformSystem->rotationQuat(m_ownerId);
}

Vec3 object::CTransformComp::scale() const
{
  return m_transformSystem->scale(m_ownerId);
}

void object::CTransformComp::addVelocity(const Vec3& vel)
{
  m_transformSystem->addVelocity(m_ownerId, vel);
}

void object::CTransformComp::addAngularVelocity(const Rot& angVel)
{
  m_transformSystem->addAngularVelocity(m_ownerId, angVel);
}

void object::CTransformComp::attachToSystem(const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  m_transformSystem->attachDynamicObject(m_ownerId, pos, rot, scale);
}

void object::CTransformComp::detachFromSystem()
{
  m_transformSystem->detachDynamicObject(m_ownerId);
}