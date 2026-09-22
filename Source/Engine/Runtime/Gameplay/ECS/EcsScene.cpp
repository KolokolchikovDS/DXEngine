module;
#include <tbb/tbb.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <cmath>
#include <cstdio>
#include <algorithm>
module Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Runtime.Input.Export;

import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.InputConstants;

import Engine.Runtime.Assets.MeshAsset;

namespace
{
  FrustumData createFrustumData(const Matrix& proj, Vec3 cameraPos, Vec3 cameraDir, Vec3 cameraUp, float farClip)
  {
    core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

    FrustumData res{};

    // The corners are built from the camera basis instead of unprojecting the clip space through
    // the inverted view projection. At the engine's near to far ratio the inverse loses several
    // digits, so the far corners used to land hundreds of units off - differently on every camera
    // orientation. The sky builds its rays from those corners, so it wobbled while the meshes,
    // which transform with the view projection directly, stayed still.
    const float m22 = proj.row2().m128_f32[2];
    const float m32 = proj.row3().m128_f32[2];
    const float zn  = -m32 / m22;
    const float zf  = m22 * zn / (m22 - 1.0f);

    const float tanHalfX = 1.0f / proj.row0().m128_f32[0];
    const float tanHalfY = 1.0f / proj.row1().m128_f32[1];

    const auto forward = cameraDir.normalize();
    const auto up      = cameraUp.normalize();
    const auto right   = up.crossSIMD(forward).normalize();

    Vec3 corners[8];
    for (int idx = 0; idx < 4; ++idx)
    {
      const float offsetX = (idx < 2) ? -1.0f : 1.0f;
      const float offsetY = (idx == 0 || idx == 3) ? 1.0f : -1.0f;
      const auto direction = forward + right * (offsetX * tanHalfX) + up * (offsetY * tanHalfY);

      corners[idx]     = cameraPos + direction * zn;
      corners[idx + 4] = cameraPos + direction * zf;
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
      const Vec4& objectSphere,
      float radiusPad = 0.0f)
  {
    const auto worldMatrix = math::createWorldMatrixTRS(objectPos, objectRotation, objectScale);
    const auto centerWorld = Vec4{objectSphere.x(), objectSphere.y(), objectSphere.z(), 1.0f} * worldMatrix;

    float maxScale     = std::max(objectScale.x(), std::max(objectScale.y(), objectScale.z()));
    Vec3 worldCenter{centerWorld.x(), centerWorld.y(), centerWorld.z()};

    float worldRadius = objectSphere.w() * maxScale + radiusPad;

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

  const auto pRight        = m_input.keyboardAction(c_moveRight);
  const auto pLeft         = m_input.keyboardAction(c_moveLeft);
  const auto pForward      = m_input.keyboardAction(c_moveForward);
  const auto pBackward     = m_input.keyboardAction(c_moveBackward);
  const auto pAcceleration = m_input.keyboardAction(c_acceleration);
  const auto pUp           = m_input.keyboardAction(c_moveUp);
  const auto pDown         = m_input.keyboardAction(c_moveDown);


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

  auto pRotate = m_input.mouseAction(c_rotateCamera);

  // TEMP-PROBE: a deterministic yaw for the frames under investigation, applied through the same rotation
  // component the mouse look writes, so the culling camera reads the same pose. The render frame the app
  // reports is the clock: the update runs many times per frame while a scene loads. Gated off for
  // interactive runs: while it is on, the camera pans on its own with no input held.
  constexpr bool c_probePanCamera = false;
  const bool probePan = c_probePanCamera && m_probeFrame >= 6000;
  constexpr float c_probePanMouseDelta = 4.0f;

  if (c_probePanCamera && (m_probeFrame % 500) == 0)
  {
    const auto yawDegrees = math::rotatedForwardVec(pRotation->rotation).toRotator().yaw();
    std::fprintf(stderr, "TEMP-PROBE: ecs frame %zu, pan %d, yaw %.2f\n", m_probeFrame, probePan ? 1 : 0, yawDegrees);
    std::fflush(stderr);
  }

  if (pRotate->state() == input::EActionState::Triggered || probePan)
  {
    const auto mouseDeltaVec = probePan ? decltype(pRotate->mouseDelta()){c_probePanMouseDelta, 0.0f} : pRotate->mouseDelta();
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

void ecs::CScene::freezeCullingCamera()
{
  auto oCameraView = m_ecsWorld.tryGetView<CameraArchetype>(m_mainCamera);
  if (!oCameraView.has_value())
    return;

  auto& cameraView = oCameraView.value();

  auto pPosition = cameraView.getPtr<PositionComp>();
  auto pRotation = cameraView.getPtr<RotationComp>();
  if (!pPosition || !pRotation)
    return;

  m_frozenCullingPosition = pPosition->position;
  m_frozenCullingRotation = pRotation->rotation;
  m_cullingCameraFrozen   = true;
}

void ecs::CScene::updateRenderQueue()
{
  core::ProfileCpu pf(__FUNCTION__, c_sceneColor);

  m_renderQueue.clear();

  const auto& frustum = m_cullingCameraData.frustum;
  m_ecsWorld.forEach(
      [&](core::EntityId id, const PositionComp& pos, const RotationComp& rot, const RenderComp& rend)
      {
        // Keep camera-visible instances plus shadow casters: the shadow keep
        // frustum covers the view up to SHADOW_DISTANCE with a padded radius,
        // so behind-camera and off-edge casters survive for the shadow map.
        const bool cameraVisible = isVisible(frustum, pos.position, rot.rotation, rend.scale, rend.sphere);
        const bool shadowRelevant =
            isVisible(m_shadowKeepFrustum, pos.position, rot.rotation, rend.scale, rend.sphere, SHADOW_KEEP_MARGIN);
        if (m_cpuCullingEnabled && !cameraVisible && !shadowRelevant)
          return;
        m_renderQueue.push(id, pos.position, rot.rotation, rend.scale, rend.meshId);
      });

  m_renderQueue.build();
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

  // The frame data holds MAX_LIGHTS lights while an authored scene owns more than that: keep the ones
  // that reach this view most strongly under the punctual falloff the shading applies
  // (intensity / (1 + d^2), the range windowing left out as it only ever removes contribution),
  // instead of the first ones the world hands out. Counting lights instead of weighing them drops
  // whole streets of fixtures - the scene file's order has nothing to do with what is visible.
  constexpr size_t lightBudget = MAX_LIGHTS;
  if (m_lights.size() <= lightBudget)
    return;

  const auto contribution = [this](const LightData& light)
  {
    const auto toCamera =
        Vec3{light.positionAndRange.x(), light.positionAndRange.y(), light.positionAndRange.z()} - m_cameraPosition;
    return light.directionAndIntensity.w() / (1.0f + toCamera.lengthSq());
  };

  std::partial_sort(
      m_lights.begin(),
      m_lights.begin() + static_cast<std::ptrdiff_t>(lightBudget),
      m_lights.end(),
      [&contribution](const LightData& lhs, const LightData& rhs) { return contribution(lhs) > contribution(rhs); });
  m_lights.resize(lightBudget);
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

  // Shadow keep volume: same view truncated to SHADOW_DISTANCE (radius padded
  // at test time); feeds the shadow map with behind-camera and off-edge casters.
  const auto keepProjRow = math::createPerspectiveFovLH(pCamera->verticalFov, aspectRatio, nearClip, SHADOW_DISTANCE);
  m_shadowKeepFrustum = ::createFrustumData(keepProjRow,
                                            pPosition->position,
                                            math::rotatedForwardVec(pRotation->rotation),
                                            math::rotatedUpVec(pRotation->rotation),
                                            SHADOW_DISTANCE);

  m_cameraPosition       = pPosition->position;
  const auto rotationDegrees = math::rotatedForwardVec(pRotation->rotation).toRotator();
  m_cameraRotationDegrees    = Vec3{rotationDegrees.pitch(), rotationDegrees.yaw(), rotationDegrees.roll()};

  m_cameraData.frustum  = ::createFrustumData(projRow,
                                              pPosition->position,
                                              math::rotatedForwardVec(pRotation->rotation),
                                              math::rotatedUpVec(pRotation->rotation),
                                              farClip);
  m_cameraData.view     = viewRow.transpose();
  m_cameraData.proj     = projRow.transpose();
  m_cameraData.viewProj = viewProjRow.transpose();

  if (m_cullingCameraFrozen)
  {
    const auto frozenForward   = math::rotatedForwardVec(m_frozenCullingRotation).normalize();
    const auto cullingViewRow  = math::createLookAtMatrix(m_frozenCullingPosition, frozenForward, math::rotatedUpVec(m_frozenCullingRotation).normalize());
    const auto cullingViewProj = cullingViewRow * projRow;

    m_cullingCameraData.frustum  = ::createFrustumData(projRow,
                                                       m_frozenCullingPosition,
                                                       frozenForward,
                                                       math::rotatedUpVec(m_frozenCullingRotation),
                                                       farClip);
    m_cullingCameraData.view     = cullingViewRow.transpose();
    m_cullingCameraData.proj     = projRow.transpose();
    m_cullingCameraData.viewProj = cullingViewProj.transpose();
  }
  else
  {
    m_cullingCameraData = m_cameraData;
  }
}