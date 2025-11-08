module Engine.Runtime.Systems.Movement;
import Engine.Foundation.Math;

void sys::CMovementSystem::attachDynamicObject(EntityId id, const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  SDynamicObjectMovementData data{.rotation = rot, .position = pos,  .scale = scale};
  m_dynamicObjectsData.emplace(id, std::move(data));
}

void sys::CMovementSystem::detachDynamicObject(EntityId id)
{
  m_dynamicObjectsData.erase(id);
}

void sys::CMovementSystem::addVelocity(EntityId id, const Vec3& vel)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity += vel;
    dynamicObject.isMoving = true;
  }
}

void sys::CMovementSystem::addAngularVelocity(EntityId id, const Rot& angVel)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity += angVel;
    dynamicObject.isRotating = true;
  }
}

void sys::CMovementSystem::stopMoving(EntityId id)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity.resetToZero();
    dynamicObject.isMoving = false;
  }
}

void sys::CMovementSystem::stopRotating(EntityId id)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity.resetToZero();
    dynamicObject.isRotating = false;
  }
}

void sys::CMovementSystem::update(float dt) noexcept
{
  for (auto& data : m_dynamicObjectsData | std::views::values)
  {
    if (data.isMoving)
      data.position += data.velocity * dt;

    if (data.isRotating)
      data.rotation += data.angularVelocity * dt;
  }
}

Vec3 sys::CMovementSystem::position(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.position;
  return Vec3{};
}

Rot sys::CMovementSystem::rotation(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.rotation;
  return Rot{};
}

Quat sys::CMovementSystem::rotationQuat(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return Quat{it->second.rotation};
  return Quat{};
}

Vec3 sys::CMovementSystem::scale(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.scale;
  return Vec3::one();
}

Matrix sys::CMovementSystem::worldMatrix(EntityId id) const noexcept
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    return math::createWorldMatrixTRS(dynamicObject.position, dynamicObject.rotation, dynamicObject.scale);
  }
   return Matrix{};
}