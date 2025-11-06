module Engine.Runtime.GameObject.MovementComp;


object::CMovementComp::CMovementComp(sys::CTransformSystem& transSys, const Vec3& pos, const Rot& rot, const Vec3& scale)
  : m_transformSystem{&transSys}
{
  attachToSystem(pos, rot, scale);
}

object::CMovementComp::~CMovementComp()
{
  detachFromSystem();
}

Vec3 object::CMovementComp::position() const
{
  return m_transformSystem->position(m_ownerId);
}

Rot object::CMovementComp::rotation() const
{
  return m_transformSystem->rotation(m_ownerId);
}

Quat object::CMovementComp::rotationQuat() const
{
  return m_transformSystem->rotationQuat(m_ownerId);
}

Vec3 object::CMovementComp::scale() const
{
  return m_transformSystem->scale(m_ownerId);
}

void object::CMovementComp::addVelocity(const Vec3& vel)
{
  m_transformSystem->addVelocity(m_ownerId, vel);
}

void object::CMovementComp::addAngularVelocity(const Rot& angVel)
{
  m_transformSystem->addAngularVelocity(m_ownerId, angVel);
}

void object::CMovementComp::attachToSystem(const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  m_transformSystem->attachDynamicObject(m_ownerId, pos, rot, scale);
}

void object::CMovementComp::detachFromSystem()
{
  m_transformSystem->detachDynamicObject(m_ownerId);
}