module;
#include <tbb/tbb.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <cmath>
#include <algorithm>
module Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Runtime.Input.Export;

import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import Engine.Foundation.RenderTypes;
import Engine.Runtime.Assets.MeshAsset;

namespace
{
  constexpr float c_fixtureLightRange = 20.0f;

  FrustumData createFrustumData(const Matrix& camViewProj, Vec3 cameraPos, Vec3 cameraDir, float farClip)
  {
    core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

    FrustumData res{};

    const auto invVP = camViewProj.inverse();

    const float m22 = camViewProj.row2().m128_f32[2];
    const float m32 = camViewProj.row3().m128_f32[2];
    const float zn  = -m32 / m22;
    const float zf  = m22 * zn / (m22 - 1.0f);

    Vec3 corners[8];
    const Vec4 clipSpaceCorners[8] = {
        Vec4{-zn,  zn, 0.0f, zn}, Vec4{-zn, -zn, 0.0f, zn}, Vec4{zn, -zn, 0.0f, zn}, Vec4{zn,  zn, 0.0f, zn},
        Vec4{-zf,  zf, zf, zf}, Vec4{-zf, -zf, zf, zf}, Vec4{zf, -zf, zf, zf}, Vec4{zf,  zf, zf, zf},
    };

    for (int idx = 0; idx < 8; ++idx)
    {
      auto point4  = clipSpaceCorners[idx] * invVP;
      float invW   = 1.0f / point4.w();
      corners[idx] = Vec3(point4.x() * invW, point4.y() * invW, point4.z() * invW);
    }

    const auto& nTL = corners[0];
    const auto& nBL = corners[1];
    const auto& nBR = corners[2];
    const auto& nTR = corners[3];
    const auto& fTL = corners[4];
    const auto& fBL = corners[5];
    const auto& fBR = corners[6];
    const auto& fTR = corners[7];

    auto computePlane = [&](int planeIndex, const Vec3& p1, const Vec3& p2, const Vec3& p3)
    {
      auto edge1       = (p2 - p1).normalize();
      auto edge2       = (p3 - p1).normalize();
      auto planeNormal = edge1.crossSIMD(edge2).normalize();

      res.planes[planeIndex].normal   = planeNormal;
      auto mid                        = (p1 + p2 + p3) / 3.0f;
      res.planes[planeIndex].position = mid;

      res.planes[planeIndex].padding  = 0.0f;
      res.planes[planeIndex].padding1 = 0.0f;
    };

    computePlane(FRUSTUM_PLANE_LEFT, nTL, fTL, nBL);
    computePlane(FRUSTUM_PLANE_RIGHT, nBR, fBR, nTR);
    computePlane(FRUSTUM_PLANE_TOP, nTL, nTR, fTL);
    computePlane(FRUSTUM_PLANE_BOTTOM, nBR, nBL, fBR);

    res.planes[FRUSTUM_PLANE_NEAR].normal   = cameraDir.normalize();
    auto nearCenter                         = (nTL + nTR + nBL + nBR) / 4.0f;
    res.planes[FRUSTUM_PLANE_NEAR].position = nearCenter;
    res.planes[FRUSTUM_PLANE_FAR].normal    = cameraDir.normalize() * -1.0f;
    auto farCenter                          = (fTL + fTR + fBL + fBR) / 4.0f;
    res.planes[FRUSTUM_PLANE_FAR].position  = farCenter;


    res.cone.tip       = cameraPos;
    res.cone.direction = cameraDir;
    res.cone.height    = farClip;

    float coneRadius = farCenter.distance(fTL);
    res.cone.angle   = 2.0f * std::atan(coneRadius / farClip);

    auto totalCenter = (nearCenter + farCenter) / 2.0f;

    float maxDistSq = 0.0f;
    for (const auto& corner : corners)
    {
      float d2 = totalCenter.distanceSq(corner);
      if (d2 > maxDistSq)
        maxDistSq = d2;
    }

    for (int idx = 0; idx < 8; ++idx)
    {
      const auto& corner = corners[idx];
      res.corners[idx]   = Vec4{corner.x(), corner.y(), corner.z(), 0.0f};
    }

    res.sphere = Vec4(totalCenter.x(), totalCenter.y(), totalCenter.z(), std::sqrt(maxDistSq));

    return res;
  }

  float signedDistanceToPlane(const Vec3& point, const Vec3& planeNormal, const Vec3& planePoint)
  {
    return planeNormal.dot(point - planePoint);
  }

  bool frustumCullSphere(
      const FrustumData& frustum,
      const Vec3& sphereCenter,
      float sphereRadius)
  {
    for (int idx = 0; idx < 6; ++idx)
    {
      float dist = signedDistanceToPlane(
          sphereCenter,
          frustum.planes[idx].normal,
          frustum.planes[idx].position);

      if (dist < -sphereRadius)
        return false;
    }
    return true;
  }

  bool isVisible(
      const FrustumData& frustum,
      const Vec3& objectPos,
      const Quat& objectRotation,
      const Vec3& objectScale,
      const Vec4& objectSphere)
  {
    const auto worldMatrix = math::createWorldMatrixTRS(objectPos, objectRotation, objectScale);
    const auto centerWorld = Vec4{objectSphere.x(), objectSphere.y(), objectSphere.z(), 1.0f} * worldMatrix;

    float maxScale     = std::max(objectScale.x(), std::max(objectScale.y(), objectScale.z()));
    Vec3 worldCenter{centerWorld.x(), centerWorld.y(), centerWorld.z()};

    float worldRadius = objectSphere.w() * maxScale;

    {
      float sumRadii = frustum.sphere.w() + worldRadius;
      float dx       = frustum.sphere.x() - worldCenter.x();
      float dy       = frustum.sphere.y() - worldCenter.y();
      float dz       = frustum.sphere.z() - worldCenter.z();
      float distSq   = dx * dx + dy * dy + dz * dz;
      if (distSq > sumRadii * sumRadii)
        return false;
    }

    return frustumCullSphere(frustum, worldCenter, worldRadius);
  }
}

void ecs::CScene::updateMainCameraMovement(float dt)
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  auto oCameraView = m_ecsWorld.tryGetView<CameraArchetype>(m_mainCamera);
  if (!oCameraView.has_value())
  {
    logError("ecs::CEcsScene::updateMainCameraMovement - tryGetView failed");
    return;
  }
  auto& cameraView = oCameraView.value();

  auto pPosition = cameraView.getPtr<PositionComp>();
  if (!pPosition)
  {
    logError("ecs::CEcsScene::updateMainCameraMovement - getPtr<PositionComp> failed");
    return;
  }

  auto pRotation = cameraView.getPtr<RotationComp>();
  if (!pRotation)
  {
    logError("ecs::CEcsScene::updateMainCameraMovement - getPtr<RotationComp> failed");
    return;
  }

  auto pVelocity = cameraView.getPtr<VelocityComp>();
  if (!pVelocity)
  {
    logError("ecs::CEcsScene::updateMainCameraMovement - getPtr<VelocityComp> failed");
    return;
  }

  const auto pRight        = m_input.keyboardAction("MoveRight");
  const auto pLeft         = m_input.keyboardAction("MoveLeft");
  const auto pForward      = m_input.keyboardAction("MoveForward");
  const auto pBackward     = m_input.keyboardAction("MoveBackward");
  const auto pAcceleration = m_input.keyboardAction("Acceleration");
  const auto pUp           = m_input.keyboardAction("moveUp");
  const auto pDown         = m_input.keyboardAction("moveDown");


  if (!pRight || !pLeft || !pForward || !pBackward || !pAcceleration || !pUp || !pDown)
    return;

  float factor = 1.0f;
  if (pAcceleration->state() == input::EActionState::Triggered)
    factor = CAMERA_ACCELERATION_MULTIPLIER;

  Vec3 velocity{};
  if (pRight->state() == input::EActionState::Triggered)
    velocity += math::rotatedRightVec(pRotation->rotation) * CAMERA_MOVE_SPEED * factor;
  if (pLeft->state() == input::EActionState::Triggered)
    velocity += math::rotatedLeftVec(pRotation->rotation) * CAMERA_MOVE_SPEED * factor;

  if (pForward->state() == input::EActionState::Triggered)
    velocity += math::rotatedForwardVec(pRotation->rotation) * CAMERA_MOVE_SPEED * factor;
  if (pBackward->state() == input::EActionState::Triggered)
    velocity += math::rotatedBackwardVec(pRotation->rotation) * CAMERA_MOVE_SPEED * factor;

  if (pUp->state() == input::EActionState::Triggered)
    velocity += Vec3{0.0f, 1.0f, 0.0f} * CAMERA_MOVE_SPEED * factor;
  if (pDown->state() == input::EActionState::Triggered)
    velocity += Vec3{0.0f, -1.0f, 0.0f} * CAMERA_MOVE_SPEED * factor;

  pVelocity->velocity = velocity;

  auto pRotate = m_input.mouseAction("rotateCamera");
  if (pRotate->state() == input::EActionState::Triggered)
  {
    const auto mouseDeltaVec = pRotate->mouseDelta();
    const auto pitchQuat     = math::createQuatFromAxisAngleDegrees(
        math::rotatedRightVec(pRotation->rotation),
        mouseDeltaVec.y() * CAMERA_MOUSE_SENSITIVITY * dt);
    const auto yawQuat      = math::createQuatFromAxisAngleDegrees(Vec3::up(), mouseDeltaVec.x() * CAMERA_MOUSE_SENSITIVITY * dt);
    const auto rotationQuat = pitchQuat * yawQuat;
    pRotation->rotation     = pRotation->rotation * rotationQuat;
  }
}

void ecs::CScene::updateMovement(float dt)
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  m_ecsWorld.forEach(
      [dt](core::EntityId, PositionComp& pos, const VelocityComp& vel) // TODO: need to add the ability to do this without an EntityId.
      {
        pos.position += vel.velocity * dt;
      });
}

void ecs::CScene::updateRotation(float dt)
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  m_ecsWorld.forEach(
      [dt](core::EntityId, RotationComp& rot, const AngularVelocityComp& vel)
      {
        auto angVelRotator = vel.angularVelocity * dt;
        rot.rotation       = rot.rotation * Quat{angVelRotator};
      },
      EExecutePolicy::Parallel);
}

void ecs::CScene::updateRenderQueue()
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  m_renderQueue.clear();

  const auto& frustum = m_cameraData.frustum;
  m_ecsWorld.forEach(
      [&](core::EntityId id, const PositionComp& pos, const RotationComp& rot, const RenderComp& rend)
      {
        if (m_cpuCullingEnabled && !isVisible(frustum, pos.position, rot.rotation, rend.scale, rend.sphere))
          return;
        m_renderQueue.push(id, pos.position, rot.rotation, rend.scale, rend.meshId);
      });

  m_renderQueue.build();
}

core::EntityId ecs::CScene::createMeshObject(
    const asset::CMeshAsset& mesh,
    const Vec3& position,
    const Quat& rotation,
    const Vec3& scale)
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  core::EntityId firstId = 0;
  for (const auto& part : mesh.parts())
  {
    const auto id = addBaseEntity(
        position,
        rotation,
        scale,
        part.gpuMeshId,
        static_cast<int32>(part.materialId),
        part.bounds);
    if (firstId == 0)
      firstId = id;
  }
  return firstId;
}

core::EntityId ecs::CScene::createCamera(const Vec3& position, const Quat& rotation, const PerspectiveCameraComp& camera)
{
  return addCameraEntity(position, rotation, camera);
}

core::EntityId ecs::CScene::addBaseEntity(
    const Vec3& position,
    const Quat& rotation,
    const Vec3& scale,
    core::CGpuMeshId meshId,
    int32 materialId,
    const Vec4& sphere)
{
  return m_ecsWorld.add<BaseArchetype>(
      PositionComp{.position = position},
      RotationComp{.rotation = rotation},
      VelocityComp{},
      AngularVelocityComp{},
      RenderComp{.sphere = sphere, .meshId = meshId, .materialId = materialId, .scale = scale});
}

core::EntityId ecs::CScene::addCameraEntity(const Vec3& position, const Quat& rotation, PerspectiveCameraComp camera)
{
  return m_ecsWorld.add<CameraArchetype>(
      PositionComp{.position = position},
      RotationComp{.rotation = rotation},
      VelocityComp{},
      AngularVelocityComp{},
      std::move(camera));
}

core::EntityId ecs::CScene::addLightEntity(const Vec3& position, const Quat& rotation, LightComp light)
{
  return m_ecsWorld.add<LightArchetype>(
      PositionComp{.position = position},
      RotationComp{.rotation = rotation},
      std::move(light));
}

FVector<core::EntityId> ecs::CScene::instantiateScene(const core::LoadedScene& scene)
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  FVector<core::EntityId> createdIds;

  for (const auto& node : scene.nodes)
  {
    const auto decomposition = math::decomposeWorldMatrix(node.worldTransform);

    if (node.meshIndex >= 0 && node.meshIndex < static_cast<int32>(scene.meshRanges.size()))
    {
      const auto& range = scene.meshRanges[static_cast<size_t>(node.meshIndex)];
      for (uint32 partIdx = range.firstMesh; partIdx < range.firstMesh + range.meshCount; ++partIdx)
      {
        if (partIdx >= static_cast<uint32>(scene.meshes.size()))
          break;

        const auto id = addBaseEntity(
            decomposition.position,
            decomposition.rotation,
            decomposition.scale,
            scene.meshes[partIdx],
            {},
            scene.meshBounds[partIdx]);
        createdIds.push_back(id);

        if (partIdx < static_cast<uint32>(scene.lightFixtures.size()))
        {
          const auto& fixture = scene.lightFixtures[partIdx];
          if (fixture.w() > 0.0f)
          {
            LightComp light{};
            light.type           = LIGHT_TYPE_POINT;
            light.color          = Vec3{fixture.x(), fixture.y(), fixture.z()};
            light.intensity      = fixture.w();
            light.range          = c_fixtureLightRange;
            light.innerConeAngle = 0.0f;
            light.outerConeAngle = 0.0f;
            createdIds.push_back(addLightEntity(decomposition.position, decomposition.rotation, light));
          }
        }
      }
    }

    if (node.cameraIndex >= 0 && node.cameraIndex < static_cast<int32>(scene.cameras.size()))
    {
      const auto& camera = scene.cameras[static_cast<size_t>(node.cameraIndex)];
      PerspectiveCameraComp cameraComp{};
      cameraComp.zNear          = camera.znear;
      cameraComp.zFar           = camera.zfar;
      cameraComp.verticalFov    = camera.yfov * 180.0f / 3.14159265358979323846f;
      cameraComp.viewportAspect = camera.aspect > 0.0f ? camera.aspect : 0.75f;
      createdIds.push_back(addCameraEntity(decomposition.position, decomposition.rotation, cameraComp));
    }

    if (node.lightIndex >= 0 && node.lightIndex < static_cast<int32>(scene.lights.size()))
    {
      const auto& light = scene.lights[static_cast<size_t>(node.lightIndex)];
      LightComp lightComp{};
      lightComp.type           = static_cast<int32>(light.type);
      lightComp.color          = light.color;
      lightComp.intensity      = light.intensity;
      lightComp.range          = light.range;
      lightComp.innerConeAngle = light.innerConeAngle;
      lightComp.outerConeAngle = light.outerConeAngle;
      createdIds.push_back(addLightEntity(decomposition.position, decomposition.rotation, lightComp));
    }
  }

  return createdIds;
}

void ecs::CScene::updateLights()
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  m_lights.clear();

  m_ecsWorld.forEach(
      [&](core::EntityId, const PositionComp& pos, const RotationComp& rot, const LightComp& light)
      {
        const auto direction = math::rotatedForwardVec(rot.rotation);
        LightData data{};
        data.positionAndRange      = Vec4{pos.position.x(), pos.position.y(), pos.position.z(), light.range};
        data.directionAndIntensity = Vec4{direction.x(), direction.y(), direction.z(), light.intensity};
        data.colorAndAngles        = Vec4{light.color.x(), light.color.y(), light.color.z(), light.innerConeAngle};
        data.typeAndAngles         = Vec4{light.outerConeAngle, static_cast<float>(light.type), 0.0f, 0.0f};
        m_lights.push_back(data);
      });
}

void ecs::CScene::updateFrameConstants()
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  // TODO: Optimize this. Need create once and simple move each frame.
  auto oCameraView = m_ecsWorld.tryGetView<CameraArchetype>(m_mainCamera);
  CHECK_MSG(oCameraView.has_value(), "updateFrameConstants - camera view is missing");

  auto& cameraView = oCameraView.value();

  auto pPosition = cameraView.getPtr<PositionComp>();
  CHECK_MSG(pPosition, "updateFrameConstants - PositionComp is missing");

  auto pRotation = cameraView.getPtr<RotationComp>();
  CHECK_MSG(pRotation, "updateFrameConstants - RotationComp is missing");

  auto pCamera = cameraView.getPtr<PerspectiveCameraComp>();
  CHECK_MSG(pCamera, "updateFrameConstants - PerspectiveCameraComp is missing");

  const float nearClip   = pCamera->zNear;
  const float farClip    = pCamera->zFar;
  const auto aspectRatio = static_cast<float>(m_window.width) / static_cast<float>(m_window.height);
  const auto projRow     = math::createPerspectiveFovLH(pCamera->verticalFov, aspectRatio, nearClip, farClip);

  const auto viewRow = math::createLookAtMatrix(
      pPosition->position,
      math::rotatedForwardVec(pRotation->rotation).normalize(),
      math::rotatedUpVec(pRotation->rotation).normalize());

  const auto viewProjRow = viewRow * projRow;

  m_cameraPosition       = pPosition->position;
  const auto rotationDegrees = math::rotatedForwardVec(pRotation->rotation).toRotator();
  m_cameraRotationDegrees    = Vec3{rotationDegrees.pitch(), rotationDegrees.yaw(), rotationDegrees.roll()};

  m_cameraData.frustum  = ::createFrustumData(viewProjRow, pPosition->position, math::rotatedForwardVec(pRotation->rotation), farClip);
  m_cameraData.view     = viewRow.transpose();
  m_cameraData.proj     = projRow.transpose();
  m_cameraData.viewProj = viewProjRow.transpose();
}