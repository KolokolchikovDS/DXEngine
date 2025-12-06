module Engine.Runtime.Systems.Movement;
import Engine.Foundation.Math;


void sys::CMovementSystem::attachDynamicObject(core::CObjectId id, const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  SDynamicObjectMovementData data{.rotation = rot, .position = pos, .scale = scale,
                                  .instanceId = m_instanceDataManager.reserveInstanceIndex()};
  m_dynamicObjectsData.emplace(id, std::move(data));
}

void sys::CMovementSystem::detachDynamicObject(core::CObjectId id)
{
  m_dynamicObjectsData.erase(id);
}

void sys::CMovementSystem::addVelocity(core::CObjectId id, const Vec3& vel)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity += vel;
    dynamicObject.isMoving = true;
  }
}

void sys::CMovementSystem::addAngularVelocity(core::CObjectId id, const Rot& angVel)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity += angVel;
    dynamicObject.isRotating = true;
  }
}

void sys::CMovementSystem::stopMoving(core::CObjectId id)
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity.resetToZero();
    dynamicObject.isMoving = false;
  }
}

void sys::CMovementSystem::stopRotating(core::CObjectId id)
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

Vec3 sys::CMovementSystem::position(core::CObjectId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.position;
  return Vec3{};
}

Rot sys::CMovementSystem::rotation(core::CObjectId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.rotation;
  return Rot{};
}

Quat sys::CMovementSystem::rotationQuat(core::CObjectId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return Quat{it->second.rotation};
  return Quat{};
}

Vec3 sys::CMovementSystem::scale(core::CObjectId id) const
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
    return it->second.scale;
  return Vec3::one();
}

Matrix sys::CMovementSystem::worldMatrix(core::CObjectId id) const noexcept
{
  if (auto it = m_dynamicObjectsData.find(id); it != m_dynamicObjectsData.end())
  {
    auto& dynamicObject = it->second;
    return math::createWorldMatrixTRS(dynamicObject.position, dynamicObject.rotation, dynamicObject.scale);
  }
  return Matrix{};
}

FVector<core::SCpuInstanceData> sys::CMovementSystem::instanceData() const
{
  // TODO: concat static and dynamic objects
}