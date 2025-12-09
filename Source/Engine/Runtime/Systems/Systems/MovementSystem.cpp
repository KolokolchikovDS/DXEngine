module Engine.Runtime.Systems.Movement;
import Engine.Foundation.Math;

import <ranges>;

void sys::CMovementSystem::attachDynamicObject(core::CObjectId id, const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  SDynamicObjectMovementData data{.rotation = rot, .position = pos, .scale = scale,
                                  .instanceId = m_instanceDataManager.reserveInstanceIndex()};
  m_dynamicObjects.emplace(id, std::move(data));
}

void sys::CMovementSystem::detachDynamicObject(core::CObjectId id)
{
  m_dynamicObjects.erase(id);
}

void sys::CMovementSystem::attachStaticObject(core::CObjectId id, const Vec3& pos, const Rot& rot, const Vec3& scale)
{
  // TODO: separate static and dynamic objects in InstanceData
  core::SCpuInstanceData data{.instanceId = m_instanceDataManager.reserveInstanceIndex(),
                              .worldMatrix = math::createWorldMatrixTRS(pos, rot, scale).transpose()};
  m_staticObjects.emplace(id, data);
}

void sys::CMovementSystem::detachStaticObject(core::CObjectId id)
{
  m_staticObjects.erase(id);
}

void sys::CMovementSystem::addVelocity(core::CObjectId id, const Vec3& vel)
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity += vel;
    dynamicObject.isMoving = true;
  }
}

void sys::CMovementSystem::addAngularVelocity(core::CObjectId id, const Rot& angVel)
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity += angVel;
    dynamicObject.isRotating = true;
  }
}

void sys::CMovementSystem::stopMoving(core::CObjectId id)
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.velocity.resetToZero();
    dynamicObject.isMoving = false;
  }
}

void sys::CMovementSystem::stopRotating(core::CObjectId id)
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
  {
    auto& dynamicObject = it->second;
    dynamicObject.angularVelocity.resetToZero();
    dynamicObject.isRotating = false;
  }
}

void sys::CMovementSystem::update(float dt) noexcept
{
  for (auto& data : m_dynamicObjects | std::views::values)
  {
    if (data.isMoving)
      data.position += data.velocity * dt;

    if (data.isRotating)
      data.rotation += data.angularVelocity * dt;
  }
}

Vec3 sys::CMovementSystem::position(core::CObjectId id) const
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
    return it->second.position;
  return Vec3{};
}

Rot sys::CMovementSystem::rotation(core::CObjectId id) const
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
    return it->second.rotation;
  return Rot{};
}

Quat sys::CMovementSystem::rotationQuat(core::CObjectId id) const
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
    return Quat{it->second.rotation};
  return Quat{};
}

Vec3 sys::CMovementSystem::scale(core::CObjectId id) const
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
    return it->second.scale;
  return Vec3::one();
}

Matrix sys::CMovementSystem::worldMatrix(core::CObjectId id) const noexcept
{
  if (auto it = m_dynamicObjects.find(id); it != m_dynamicObjects.end())
  {
    auto& dynamicObject = it->second;
    return math::createWorldMatrixTRS(dynamicObject.position, dynamicObject.rotation, dynamicObject.scale);
  }
  return Matrix{};
}
// TODO: FIX THIS METHODS !!!!!!!!!!!!!!!!!!!!!!!!!
FVector<core::SCpuInstanceData> sys::CMovementSystem::cpuInstanceData() const
{
  FVector<core::SCpuInstanceData> res;
  res.reserve(m_staticObjects.size() + m_dynamicObjects.size());

  for (auto&& data : m_staticObjects)
    res.push_back(data.second);

  auto dynamicObjectsInstanceDataView = m_dynamicObjects |
                                        std::views::transform(
                                            [](auto&& pair)
                                            {
                                              return core::SCpuInstanceData{.instanceId = pair.second.instanceId,
                                                                            .worldMatrix = math::createWorldMatrixTRS(
                                                                                pair.second.position,
                                                                                pair.second.rotation,
                                                                                pair.second.scale).transpose()};
                                            });
  for (auto&& data : dynamicObjectsInstanceDataView)
    res.push_back(data);

  return res;
}
// TODO: FIX THIS METHODS !!!!!!!!!!!!!!!!!!!!!!!!!
FVector<core::SGpuInstanceData> sys::CMovementSystem::gpuInstanceData() const
{
  FVector<core::SGpuInstanceData> res;
  res.reserve(m_staticObjects.size() + m_dynamicObjects.size());

  auto staticObjectsInstanceDataView = m_staticObjects | std::views::transform(
                                            [](auto&& pair)
                                            {
                                              return core::SGpuInstanceData{
                                                  .worldMatrix = pair.second.worldMatrix};
                                            });
  
  for (auto&& data : staticObjectsInstanceDataView)
    res.push_back(data);

  auto dynamicObjectsInstanceDataView = m_dynamicObjects |
                                        std::views::transform(
                                            [](auto&& pair)
                                            {
                                              return core::SGpuInstanceData{
                                                  .worldMatrix = math::createWorldMatrixTRS(
                                                      pair.second.position,
                                                      pair.second.rotation,
                                                      pair.second.scale).transpose()};
                                            });
  for (auto&& data : dynamicObjectsInstanceDataView)
    res.push_back(data);

  return res;
}

core::CInstanceId sys::CMovementSystem::instanceId(core::CObjectId id) const
{
  if (m_dynamicObjects.contains(id))
    return m_dynamicObjects.at(id).instanceId;
  if (m_staticObjects.contains(id))
    return m_staticObjects.at(id).instanceId;
  return core::CInstanceId{};
}