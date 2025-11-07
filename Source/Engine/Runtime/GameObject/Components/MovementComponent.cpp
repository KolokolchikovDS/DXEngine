module Engine.Runtime.GameObject.MovementComponent;


object::CMovementComponent::CMovementComponent(
    EntityId ownerId,
    const Vec3& pos,
    const Rot& rot,
    const Vec3& scale)
  : m_ownerId{ownerId}
{
  attachToSystem(pos, rot, scale);
}

object::CMovementComponent::~CMovementComponent()
{
  detachFromSystem();
}

Vec3 object::CMovementComponent::position() const
{
  return m_transformSystem->position(m_ownerId);
}

Rot object::CMovementComponent::rotation() const
{
  return m_transformSystem->rotation(m_ownerId);
}

Quat object::CMovementComponent::rotationQuat() const
{
  return m_transformSystem->rotationQuat(m_ownerId);
}

Vec3 object::CMovementComponent::scale() const
{
  return m_transformSystem->scale(m_ownerId);
}

void object::CMovementComponent::addVelocity(const Vec3& vel)
{
  m_transformSystem->addVelocity(m_ownerId, vel);
}

void object::CMovementComponent::addAngularVelocity(const Rot& angVel)
{
  m_transformSystem->addAngularVelocity(m_ownerId, angVel);
}

void object::CMovementComponent::attachToSystem(const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  // TODO need registry
  m_transformSystem->attachDynamicObject(m_ownerId, pos, rot, scale);
}

void object::CMovementComponent::detachFromSystem()
{
  m_transformSystem->detachDynamicObject(m_ownerId);
}