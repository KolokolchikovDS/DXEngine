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

namespace
{
  constexpr auto c_csNearTL = Vec4(-1, 1, 0, 1);
  constexpr auto c_csNearBL = Vec4(-1, -1, 0, 1);
  constexpr auto c_csNearBR = Vec4(1, -1, 0, 1);
  constexpr auto c_csNearTR = Vec4(1, 1, 0, 1);
  constexpr auto c_csFarTL  = Vec4(-1, 1, 1, 1);
  constexpr auto c_csFarBL  = Vec4(-1, -1, 1, 1);
  constexpr auto c_csFarBR  = Vec4(1, -1, 1, 1);
  constexpr auto c_csFarTR  = Vec4(1, 1, 1, 1);


  FrustumData createFrustumData(const Matrix& camViewProj, Vec3 cameraPos, Vec3 cameraDir, float farClip)
  {
    core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

    FrustumData res{};

    const auto invVP = camViewProj.inverse();

    Vec3 corners[8];
    const Vec4* clipSpaceCorners[8] = {
        &c_csNearTL, &c_csNearBL, &c_csNearBR, &c_csNearTR,
        &c_csFarTL, &c_csFarBL, &c_csFarBR, &c_csFarTR
    };

    for (int idx = 0; idx < 8; ++idx)
    {
      auto point4 = (*clipSpaceCorners[idx]) * invVP;
      float invW  = 1.0f / point4.w();
      corners[idx]  = Vec3(point4.x() * invW, point4.y() * invW, point4.z() * invW);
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
      auto edge1 = (p2 - p1).normalize();
      auto edge2 = (p3 - p1).normalize();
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
      res.corners[idx]     = Vec4{corner.x(), corner.y(), corner.z(), 0.0f};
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
      float objectScale,
      const Vec4& objectSphere)
  {
    float worldCenterX = objectPos.x() + objectSphere.x() * objectScale;
    float worldCenterY = objectPos.y() + objectSphere.y() * objectScale;
    float worldCenterZ = objectPos.z() + objectSphere.z() * objectScale;
    Vec3 worldCenter{worldCenterX, worldCenterY, worldCenterZ};

    float worldRadius = objectSphere.w() * objectScale;

    {
      float sumRadii = frustum.sphere.w() + worldRadius;
      float dx       = frustum.sphere.x() - worldCenterX;
      float dy       = frustum.sphere.y() - worldCenterY;
      float dz       = frustum.sphere.z() - worldCenterZ;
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
    factor = 10.0f;

  Vec3 velocity{};
  if (pRight->state() == input::EActionState::Triggered)
    velocity += math::rotatedRightVec(pRotation->rotation) * 100 * factor;
  if (pLeft->state() == input::EActionState::Triggered)
    velocity += math::rotatedLeftVec(pRotation->rotation) * 100 * factor;

  if (pForward->state() == input::EActionState::Triggered)
    velocity += math::rotatedForwardVec(pRotation->rotation) * 100 * factor;
  if (pBackward->state() == input::EActionState::Triggered)
    velocity += math::rotatedBackwardVec(pRotation->rotation) * 100 * factor;

  if (pUp->state() == input::EActionState::Triggered)
    velocity += Vec3{0.0f, 1.0f, 0.0f} * 100 * factor;
  if (pDown->state() == input::EActionState::Triggered)
    velocity += Vec3{0.0f, -1.0f, 0.0f} * 100 * factor;

  pVelocity->velocity = velocity;

  const auto sens = 12.0f;

  auto pRotate = m_input.mouseAction("rotateCamera");
  if (pRotate->state() == input::EActionState::Triggered)
  {
    const auto mouseDeltaVec = pRotate->mouseDelta();
    const auto pitchQuat = math::createQuatFromAxisAngleDegrees(math::rotatedRightVec(pRotation->rotation), mouseDeltaVec.y() * sens * dt);
    const auto yawQuat = math::createQuatFromAxisAngleDegrees(Vec3::up(), mouseDeltaVec.x() * sens * dt);
    const auto rotationQuat = pitchQuat * yawQuat;
    pRotation->rotation = pRotation->rotation * rotationQuat;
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

  tbb::combinable<FVector<std::tuple<core::EntityId, Matrix, Matrix, core::CGpuMeshId>>> collectedCommands;
  m_ecsWorld.forEach(
      [&](core::EntityId id, const PositionComp& pos, const RotationComp& rot, const RenderComp& rend)
      {
        if (isVisible(frustum, pos.position, rend.scale, rend.sphere))
        {
          auto world = math::createWorldMatrixTRS(pos.position, rot.rotation, Vec3{rend.scale, rend.scale, rend.scale}).transpose();
          auto mvp   = m_cameraData.viewProj * world;
          collectedCommands.local().emplace_back(id, std::move(world), std::move(mvp), rend.meshId);
        }
      },
      EExecutePolicy::Parallel);

  collectedCommands.combine_each(
      [&](FVector<std::tuple<core::EntityId, Matrix, Matrix, core::CGpuMeshId>>& commands)
      {
        for (auto& [id, world, mvp, meshId] : commands)
          m_renderQueue.push(id, world, mvp, meshId);
      });

  m_renderQueue.build();
}

void ecs::CScene::updateLights()
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  m_lights.clear();

  tbb::combinable<FVector<LightData>> collectedLights;
  m_ecsWorld.forEach(
      [&](core::EntityId, const PositionComp& pos, const RotationComp& rot, const LightComp& light)
      {
        LightData data{};
        data.position        = pos.position;
        data.direction       = math::rotatedForwardVec(rot.rotation);
        data.color           = light.color;
        data.intensity       = light.intensity;
        data.range           = light.range;
        data.innerConeAngle  = light.innerConeAngle;
        data.outerConeAngle  = light.outerConeAngle;
        data.type            = static_cast<uint32>(light.type);
        collectedLights.local().push_back(std::move(data));
      },
      EExecutePolicy::Parallel);

  collectedLights.combine_each([&](FVector<LightData>& lights) { m_lights.append_range(std::move(lights)); });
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

  const float farClip    = pCamera->zFar;
  const auto aspectRatio = static_cast<float>(m_window.width) / static_cast<float>(m_window.height);
  const auto projRow     = math::createPerspectiveFovLH(pCamera->verticalFov, aspectRatio, 1.0f, farClip);

  const auto viewRow = math::createLookAtMatrix(
      pPosition->position,
      math::rotatedForwardVec(pRotation->rotation).normalize(),
      math::rotatedUpVec(pRotation->rotation).normalize());

  const auto viewProjRow = viewRow * projRow;

  m_cameraData.frustum  = ::createFrustumData(viewProjRow, pPosition->position, math::rotatedForwardVec(pRotation->rotation), farClip);
  m_cameraData.view     = viewRow.transpose();
  m_cameraData.proj     = projRow.transpose();
  m_cameraData.viewProj = viewProjRow.transpose();
}