module Engine.Graphics.RenderFrontend;

import Engine.Foundation.Math;
import Engine.Foundation.Logger;

import <cmath>;

namespace
{
  gfx::SFrustumCone createFrustumCone(const Matrix& camViewProjInv, Vec3 cameraPos, Vec3 cameraDir, float farClip)
  {
    gfx::SFrustumCone cone;

    cone.tip       = cameraPos;
    cone.direction = cameraDir;
    cone.height    = farClip;
    
    auto csFarTL = Vec3(-1, 1, 1);
    auto csFarBL = Vec3(-1, -1, 1);
    auto csFarBR = Vec3(1, -1, 1);
    auto csFarTR = Vec3(1, 1, 1);

    auto farTL4 = Vec4(csFarTL.x(), csFarTL.y(), csFarTL.z(), 1.0f) * camViewProjInv;
    auto farBL4 = Vec4(csFarBL.x(), csFarBL.y(), csFarBL.z(), 1.0f) * camViewProjInv;
    auto farBR4 = Vec4(csFarBR.x(), csFarBR.y(), csFarBR.z(), 1.0f) * camViewProjInv;
    auto farTR4 = Vec4(csFarTR.x(), csFarTR.y(), csFarTR.z(), 1.0f) * camViewProjInv;
    
    farTL4 /= farTL4.w();
    farBL4 /= farBL4.w();
    farBR4 /= farBR4.w();
    farTR4 /= farTR4.w();
    
    Vec3 farTL(farTL4.x(), farTL4.y(), farTL4.z());
    Vec3 farBL(farBL4.x(), farBL4.y(), farBL4.z());
    Vec3 farBR(farBR4.x(), farBR4.y(), farBR4.z());
    Vec3 farTR(farTR4.x(), farTR4.y(), farTR4.z());
    
    auto farCenter = (farTL + farBL + farBR + farTR) / 4.0f;
    
    float r = farCenter.distance(farTL); 
    
    cone.angle = 2.0f * std::atan(r / farClip);
    return cone;
  }
  
  gfx::SFrustumData createFrustumData(const Matrix& camViewProj, Vec3 cameraPos, Vec3 cameraDir, float farClip)
  {
    gfx::SFrustumData res;

    auto invVP = camViewProj.inverse();

    auto csNearTL = Vec3(-1, 1, 0);
    auto csNearBL = Vec3(-1, -1, 0);
    auto csNearBR = Vec3(1, -1, 0);
    auto csNearTR = Vec3(1, 1, 0);

    auto csFarTL = Vec3(-1, 1, 1);
    auto csFarBL = Vec3(-1, -1, 1);
    auto csFarBR = Vec3(1, -1, 1);
    auto csFarTR = Vec3(1, 1, 1);

    auto nearTL = Vec4(csNearTL.x(), csNearTL.y(), csNearTL.z(), 1.0f) * invVP;
    auto nearBL = Vec4(csNearBL.x(), csNearBL.y(), csNearBL.z(), 1.0f) * invVP;
    auto nearBR = Vec4(csNearBR.x(), csNearBR.y(), csNearBR.z(), 1.0f) * invVP;
    auto nearTR = Vec4(csNearTR.x(), csNearTR.y(), csNearTR.z(), 1.0f) * invVP;

    auto farTL = Vec4(csFarTL.x(), csFarTL.y(), csFarTL.z(), 1.0f) * invVP;
    auto farBL = Vec4(csFarBL.x(), csFarBL.y(), csFarBL.z(), 1.0f) * invVP;
    auto farBR = Vec4(csFarBR.x(), csFarBR.y(), csFarBR.z(), 1.0f) * invVP;
    auto farTR = Vec4(csFarTR.x(), csFarTR.y(), csFarTR.z(), 1.0f) * invVP;

    nearTL /= nearTL.w();
    nearBL /= nearBL.w();
    nearBR /= nearBR.w();
    nearTR /= nearTR.w();

    farTL /= farTL.w();
    farBL /= farBL.w();
    farBR /= farBR.w();
    farTR /= farTR.w();

    {
      auto nearH = (nearTL + nearBL) / 2.0f;
      auto farH  = (farTL + farBL) / 2.0f;
      auto u     = (farH - nearH).normalize();
      auto v     = (nearTL - nearBL).normalize();
      auto w     = u.crossSIMD(v).normalize();

      auto pLeft      = &res.planes[gfx::FRUSTUM_PLANE_LEFT];
      pLeft->normal   = Vec3{w.x(), w.y(), w.z()};
      auto pos        = (nearH + farH) / 2.0f;
      pLeft->position = Vec3{pos.x(), pos.y(), pos.z()};
    }

    {
      auto nearH = (nearTR + nearBR) / 2.0f;
      auto farH  = (farTR + farBR) / 2.0f;
      auto u     = (farH - nearH).normalize();
      auto v     = (nearBR - nearTR).normalize();
      auto w     = u.crossSIMD(v).normalize();

      auto pRight      = &res.planes[gfx::FRUSTUM_PLANE_RIGHT];
      pRight->normal   = Vec3{w.x(), w.y(), w.z()};
      auto pos         = (nearH + farH) / 2.0f;
      pRight->position = Vec3{pos.x(), pos.y(), pos.z()};
    }

    {
      auto nearH = (nearTL + nearTR) / 2.0f;
      auto farH  = (farTL + farTR) / 2.0f;
      auto u     = (farH - nearH).normalize();
      auto v     = (nearTR - nearTL).normalize();
      auto w     = u.crossSIMD(v).normalize();

      auto pTop      = &res.planes[gfx::FRUSTUM_PLANE_TOP];
      pTop->normal   = Vec3{w.x(), w.y(), w.z()};
      auto pos       = (nearH + farH) / 2.0f;
      pTop->position = Vec3{pos.x(), pos.y(), pos.z()};
    }

    {
      auto nearH = (nearBL + nearBR) / 2.0f;
      auto farH  = (farBL + farBR) / 2.0f;
      auto u     = (farH - nearH).normalize();
      auto v     = (nearBL - nearBR).normalize();
      auto w     = u.crossSIMD(v).normalize();

      auto pBottom      = &res.planes[gfx::FRUSTUM_PLANE_BOTTOM];
      pBottom->normal   = Vec3{w.x(), w.y(), w.z()};
      auto pos          = (nearH + farH) / 2.0f;
      pBottom->position = Vec3{pos.x(), pos.y(), pos.z()};
    }

    {
      auto u = (nearTR - nearTL).normalize();
      auto v = (nearTL - nearBL).normalize();
      auto w = u.crossSIMD(v).normalize();

      auto pNear      = &res.planes[gfx::FRUSTUM_PLANE_NEAR];
      pNear->normal   = Vec3{w.x(), w.y(), w.z()};
      auto pos        = (nearTL + nearBR) / 2.0f;
      pNear->position = Vec3{pos.x(), pos.y(), pos.z()};
    }

    {
      auto u = (farTL - farTR).normalize();
      auto v = (farTL - farBL).normalize();
      auto w = u.crossSIMD(v).normalize();

      auto pFar      = &res.planes[gfx::FRUSTUM_PLANE_FAR];
      pFar->normal   = Vec3{w.x(), w.y(), w.z()};
      auto pos       = (farTL + farBR) / 2.0f;
      pFar->position = Vec3{pos.x(), pos.y(), pos.z()};
    }

    res.cone = createFrustumCone(invVP, cameraPos, cameraDir, farClip);
    
    return res;
  }
}

FVector<gfx::SRenderBatch> gfx::createRenderBatches(const gameplay::CScene& scene)
{
  const auto& renderSystem = scene.systems().renderSystem();
  const auto& batches      = renderSystem.meshBatches();

  FVector<SRenderBatch> res;
  res.reserve(batches.size());

  uint32 firstInstanceCounter = 0;
  for (const auto& batch : batches)
  {
    SRenderBatch rb;
    rb.meshRenderItem    = batch.drawingInfo();
    rb.meshletRenderItem = batch.meshletInfo();
    rb.instanceOffset    = firstInstanceCounter;
    rb.instanceCount     = batch.instanceIndexes().size();

    res.push_back(std::move(rb));
    firstInstanceCounter += static_cast<uint32>(batch.instanceIndexes().size());
  }

  return res;
}

FVector<core::CInstanceId> gfx::allRenderableObjectsInstanceId(const gameplay::CScene& scene)
{
  const auto& renderSystem = scene.systems().renderSystem();
  const auto& batches      = renderSystem.meshBatches();

  FVector<core::CInstanceId> res(renderSystem.objectsCount());

  uint32 currentStartIndex = 0;

  for (const auto& batch : batches)
  {
    const auto& indexes = batch.instanceIndexes();
    memcpy(res.data() + currentStartIndex, indexes.data(), sizeof(gameplay::CMeshBatch::instances_type) * indexes.size());
    currentStartIndex += static_cast<uint32>(indexes.size());
  }

  return res;
}

gfx::SCpuFrameConstants gfx::createFrameConstants(const gameplay::CScene& scene, core::SWindowDimensions window)
{
  SCpuFrameConstants res{};

  const auto pCameraObj = scene.mainPerspectiveCamera();
  if (!pCameraObj)
  {
    logError("createFrameConstants = Fail to getting camera object");
    return res;
  }

  const auto pCameraInfo = pCameraObj->components().cameraComponent();
  if (!pCameraInfo)
  {
    logError("createFrameConstants = Fail to getting pCameraInfo");
    return res;
  }

  const auto pCameraMovementComponent = pCameraObj->components().transformComponent();
  if (!pCameraMovementComponent)
  {
    logError("createFrameConstants = Fail to getting pCameraMovementComponent");
    return res;
  }

  constexpr float farClip = 100000.0f; //TODO: implement settings
  const auto aspectRatio = static_cast<float>(window.width) / window.height;
  const auto projRow     = math::createPerspectiveFovLH(90.0f, aspectRatio, 1.0f, farClip); 

  const auto& transform = pCameraMovementComponent->transform();

  const auto viewRow = math::createLookAtMatrix(
      pCameraMovementComponent->transform().translation(),
      transform.forwardVector(),
      transform.upVector());

  const auto viewProjRow = viewRow * projRow;
  res.frustum = ::createFrustumData(viewProjRow, transform.translation(), transform.forwardVector(), farClip);
  res.view     = viewRow.transpose();
  res.proj     = projRow.transpose();
  res.viewProj = viewProjRow.transpose();

  return res;
}