module Engine.Runtime.GameObject.MovementComponent;
import Engine.Runtime.Systems.Movement;

object::CMovementComponent::CMovementComponent(
    EntityId ownerId,
    sys::CMovementSystem* moveSys,
    const Vec3& pos,
    const Rot& rot,
    const Vec3& scale)
  : m_ownerId{ownerId},
    m_movementSystem{moveSys}
{
  attachToSystem(pos, rot, scale);
}

object::CMovementComponent::~CMovementComponent()
{
  detachFromSystem();
}

Vec3 object::CMovementComponent::position() const
{
  return m_movementSystem->position(m_ownerId);
}

Rot object::CMovementComponent::rotation() const
{
  return m_movementSystem->rotation(m_ownerId);
}

Quat object::CMovementComponent::rotationQuat() const
{
  return m_movementSystem->rotationQuat(m_ownerId);
}

Vec3 object::CMovementComponent::scale() const
{
  return m_movementSystem->scale(m_ownerId);
}

void object::CMovementComponent::addVelocity(const Vec3& vel)
{
  m_movementSystem->addVelocity(m_ownerId, vel);
}

void object::CMovementComponent::addAngularVelocity(const Rot& angVel)
{
  m_movementSystem->addAngularVelocity(m_ownerId, angVel);
}

void object::CMovementComponent::attachToSystem(const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  m_movementSystem->attachDynamicObject(m_ownerId, pos, rot, scale);
}

void object::CMovementComponent::detachFromSystem()
{
  m_movementSystem->detachDynamicObject(m_ownerId);
}