export module Engine.Graphics.RenderFrontend;

import Engine.Graphics.Core.Types;

import Engine.Runtime.Gameplay.Scene;
import Engine.Runtime.Gameplay.Systems.Render.MeshBatch;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import Engine.Foundation.InstanceId;


export namespace gfx
{
  FVector<SRenderBatch> createRenderBatches(const gameplay::CScene& scene)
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
      rb.instanceOffset     = firstInstanceCounter;
      rb.instanceCount      = batch.instanceIndexes().size();

      res.push_back(std::move(rb));
      firstInstanceCounter += static_cast<uint32>(batch.instanceIndexes().size());
    }

    return res;
  }

  FVector<core::CInstanceId> allRenderableObjectsInstanceId(const gameplay::CScene& scene)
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

  SCpuFrameConstants createFrameConstants(const gameplay::CScene& scene, core::SWindowDimensions window)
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
    const auto aspectRatio = static_cast<float>(window.width) / window.height;
    const auto projRow     = math::createPerspectiveFovLH(90.0f, aspectRatio, 1.0f, 100000.0f); //TODO: implement settings

    const auto& transform = pCameraMovementComponent->transform();

    const auto viewRow = math::createLookAtMatrix(
        pCameraMovementComponent->transform().translation(),
        transform.forwardVector(),
        transform.upVector());

    const auto viewProjRow = viewRow * projRow;

    res.view     = viewRow.transpose();
    res.proj     = projRow.transpose();
    res.viewProj = viewProjRow.transpose();

    return res;
  }
}