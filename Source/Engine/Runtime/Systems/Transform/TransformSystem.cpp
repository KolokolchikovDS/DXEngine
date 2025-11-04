module Engine.Runtime.Systems.Transform;
import Engine.Foundation.Math;

void sys::CTransformSystem::attachDynamicObject(EntityId id, const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  SDynamicObjectData data{.rotation = rot, .position = pos,  .scale = scale};
  m_dynamicObjectsData.emplace(id, std::move(data));
}

void sys::CTransformSystem::detachDynamicObject(EntityId id)
{
  m_dynamicObjectsData.erase(id);
}

void sys::CTransformSystem::addVelocity(EntityId id, const Vec3& vel)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity += vel;
    dynamicObject.isMoving = true;
  }
}

void sys::CTransformSystem::addAngularVelocity(EntityId id, const Rot& angVel)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity += angVel;
    dynamicObject.isRotating = true;
  }
}

void sys::CTransformSystem::stopMoving(EntityId id)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity.resetToZero();
    dynamicObject.isMoving = false;
  }
}

void sys::CTransformSystem::stopRotating(EntityId id)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity.resetToZero();
    dynamicObject.isRotating = false;
  }
}

void sys::CTransformSystem::update(float dt) noexcept
{
  for (auto& data : m_dynamicObjectsData | std::views::values)
  {
    if (data.isMoving)
      data.position += data.velocity * dt;

    if (data.isRotating)
      data.rotation += data.angularVelocity * dt;
  }
}

Vec3 sys::CTransformSystem::position(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.position;
  return Vec3{};
}

Rot sys::CTransformSystem::rotation(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.rotation;
  return Rot{};
}

Quat sys::CTransformSystem::rotationQuat(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return Quat{it->second.rotation};
  return Quat{};
}

Vec3 sys::CTransformSystem::scale(EntityId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.scale;
  return Vec3::one();
}

Matrix sys::CTransformSystem::worldMatrix(EntityId id) const noexcept
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    return math::createWorldMatrixTRS(dynamicObject.position, dynamicObject.rotation, dynamicObject.scale);
  }
   return Matrix{};
}