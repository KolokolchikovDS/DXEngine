module Engine.Graphics.RenderFrontend;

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


  gfx::SFrustumData createFrustumData(const Matrix& camViewProj, Vec3 cameraPos, Vec3 cameraDir, float farClip)
  {
    gfx::SFrustumData res;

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

    computePlane(gfx::FRUSTUM_PLANE_LEFT, nTL, fTL, nBL);
    computePlane(gfx::FRUSTUM_PLANE_RIGHT, nBR, fBR, nTR);
    computePlane(gfx::FRUSTUM_PLANE_TOP, nTL, fTL, nTR);
    computePlane(gfx::FRUSTUM_PLANE_BOTTOM, nBR, fBR, nBL);

    res.planes[gfx::FRUSTUM_PLANE_NEAR].normal   = cameraDir.normalize(); 
    auto nearCenter = (nTL + nTR + nBL + nBR) / 4.0f;
    res.planes[gfx::FRUSTUM_PLANE_NEAR].position = nearCenter;
    
    res.planes[gfx::FRUSTUM_PLANE_NEAR].padding  = 0.0f;
    res.planes[gfx::FRUSTUM_PLANE_NEAR].padding1 = 0.0f;

    
    res.planes[gfx::FRUSTUM_PLANE_FAR].normal   = cameraDir.normalize() * -1.0f;
    
    auto farCenter = (fTL + fTR + fBL + fBR) / 4.0f;
    res.planes[gfx::FRUSTUM_PLANE_FAR].position = farCenter;
    
    res.planes[gfx::FRUSTUM_PLANE_FAR].padding  = 0.0f;
    res.planes[gfx::FRUSTUM_PLANE_FAR].padding1 = 0.0f;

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
  const auto aspectRatio  = static_cast<float>(window.width) / window.height;
  const auto projRow      = math::createPerspectiveFovLH(90.0f, aspectRatio, 1.0f, farClip);

  const auto& transform = pCameraMovementComponent->transform();

  const auto viewRow = math::createLookAtMatrix(
      pCameraMovementComponent->transform().translation(),
      transform.forwardVector(),
      transform.upVector());

  const auto viewProjRow = viewRow * projRow;
  res.frustum            = ::createFrustumData(viewProjRow, transform.translation(), transform.forwardVector(), farClip);
  res.view               = viewRow.transpose();
  res.proj               = projRow.transpose();
  res.viewProj           = viewProjRow.transpose();

  return res;
}