module Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Runtime.Input.Export;

import Engine.Foundation.Math;
import Engine.Foundation.Logger;

import <cmath>;
import <algorithm>;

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


  core::SFrustumData createFrustumData(const Matrix& camViewProj, Vec3 cameraPos, Vec3 cameraDir, float farClip)
  {
    core::SFrustumData res;

    const auto invVP = camViewProj.inverse();

    Vec3 corners[8];
    const Vec4* clipSpaceCorners[8] = {
        &c_csNearTL, &c_csNearBL, &c_csNearBR, &c_csNearTR,
        &c_csFarTL, &c_csFarBL, &c_csFarBR, &c_csFarTR
    };

    for (int i = 0; i < 8; ++i)
    {
      auto point4 = (*clipSpaceCorners[i]) * invVP;
      float invW  = 1.0f / point4.w();
      corners[i]  = Vec3(point4.x() * invW, point4.y() * invW, point4.z() * invW);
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
      auto u = (p2 - p1).normalize();
      auto v = (p3 - p1).normalize();
      auto w = u.crossSIMD(v).normalize();

      res.planes[planeIndex].normal   = w;
      auto mid                        = (p1 + p2 + p3) / 3.0f;
      res.planes[planeIndex].position = mid;

      res.planes[planeIndex].padding  = 0.0f;
      res.planes[planeIndex].padding1 = 0.0f;
    };

    computePlane(core::FRUSTUM_PLANE_LEFT, nTL, fTL, nBL);
    computePlane(core::FRUSTUM_PLANE_RIGHT, nBR, fBR, nTR);

    computePlane(core::FRUSTUM_PLANE_TOP, nTL, nTR, fTL);
    computePlane(core::FRUSTUM_PLANE_BOTTOM, nBR, nBL, fBR);

    res.planes[core::FRUSTUM_PLANE_NEAR].normal   = cameraDir.normalize();
    auto nearCenter                               = (nTL + nTR + nBL + nBR) / 4.0f;
    res.planes[core::FRUSTUM_PLANE_NEAR].position = nearCenter;

    res.planes[core::FRUSTUM_PLANE_FAR].normal = cameraDir.normalize() * -1.0f;

    auto farCenter                               = (fTL + fTR + fBL + fBR) / 4.0f;
    res.planes[core::FRUSTUM_PLANE_FAR].position = farCenter;


    res.cone.tip       = cameraPos;
    res.cone.direction = cameraDir;
    res.cone.height    = farClip;

    float coneRadius = farCenter.distance(fTL);
    res.cone.angle   = 2.0f * std::atan(coneRadius / farClip);

    auto totalCenter = (nearCenter + farCenter) / 2.0f;

    float maxDistSq = 0.0f;
    for (const auto& p : corners)
    {
      float d2 = totalCenter.distanceSq(p);
      if (d2 > maxDistSq)
        maxDistSq = d2;
    }

    res.sphere = Vec4(totalCenter.x(), totalCenter.y(), totalCenter.z(), std::sqrt(maxDistSq));

    return res;
  }
}

core::SCpuFrameConstants ecs::CScene::frameConstants(core::SWindowDimensions window)
{
  // TODO: Optimize this. Need create once and simple move each frame.
  auto oCameraView = m_ecsWorld.tryGetView<CameraArchetype>(m_mainCamera);
  if (!oCameraView.has_value())
  {
    logError("ecs::CEcsScene::frameConstants - tryGetView failed");
    return {};
  }
  auto& cameraView = oCameraView.value();

  auto pPosition = cameraView.getPtr<PositionComp>();
  if (!pPosition)
  {
    logError("ecs::CEcsScene::frameConstants - getPtr<PositionComp> failed");
    return {};
  }

  auto pRotation = cameraView.getPtr<RotationComp>();
  if (!pRotation)
  {
    logError("ecs::CEcsScene::frameConstants - getPtr<RotationComp> failed");
    return {};
  }

  auto pCamera = cameraView.getPtr<PerspectiveCameraComp>();
  if (!pCamera)
  {
    logError("ecs::CEcsScene::frameConstants - getPtr<PerspectiveCameraComp> failed");
    return {};
  }

  const float farClip    = pCamera->zFar;
  const auto aspectRatio = static_cast<float>(window.width) / window.height;
  const auto projRow     = math::createPerspectiveFovLH(pCamera->verticalFov, aspectRatio, 1.0f, farClip);

  const auto viewRow = math::createLookAtMatrix(
      pPosition->position,
      math::rotatedForwardVec(pRotation->rotation).normalize(),
      math::rotatedUpVec(pRotation->rotation).normalize());

  const auto viewProjRow = viewRow * projRow;

  core::SCpuFrameConstants res{};
  res.frustum  = ::createFrustumData(viewProjRow, pPosition->position, math::rotatedForwardVec(pRotation->rotation), farClip);
  res.view     = viewRow.transpose();
  res.proj     = projRow.transpose();
  res.viewProj = viewProjRow.transpose();

  return res;
}

void ecs::CScene::updateMainCameraMovement(float dt)
{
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
    velocity += math::rotatedRightVec(pRotation->rotation) * 10 * factor;
  if (pLeft->state() == input::EActionState::Triggered)
    velocity += math::rotatedLeftVec(pRotation->rotation) * 10 * factor;

  if (pForward->state() == input::EActionState::Triggered)
    velocity += math::rotatedForwardVec(pRotation->rotation) * 10 * factor;
  if (pBackward->state() == input::EActionState::Triggered)
    velocity += math::rotatedBackwardVec(pRotation->rotation) * 10 * factor;

  if (pUp->state() == input::EActionState::Triggered)
    velocity += Vec3{0.0f, 1.0f, 0.0f} * 10 * factor;
  if (pDown->state() == input::EActionState::Triggered)
    velocity += Vec3{0.0f, -1.0f, 0.0f} * 10 * factor;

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
  m_ecsWorld.forEach(
      [dt](core::EntityId, PositionComp& pos, const VelocityComp& vel) // TODO: need to add the ability to do this without an EntityId.
      {
        if (vel.velocity != Vec3::zero())
          pos.position += pos.position + vel.velocity * dt;
      });
}

void ecs::CScene::updateRenderQueue()
{
  m_renderQueue.clear();

  m_ecsWorld.forEach(
      [&](core::EntityId id, const PositionComp& pos, const RotationComp& rot, const RenderComp& rend)
      {
        // TODO: add culling.
        auto matrix = math::createWorldMatrixTRS(pos.position, rot.rotation, Vec3{rend.scale, rend.scale, rend.scale}).transpose();
        m_renderQueue.push(id, std::move(matrix), rend.renderItem);
      });

  m_renderQueue.build();
}