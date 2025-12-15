export module Engine.Graphics.RenderFrontend;

import Engine.Graphics.Core.Types;

import Engine.Runtime.Scene;
import Engine.Runtime.Systems.Render.MeshBatch;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;
import Engine.Foundation.InstanceId;

import <ranges>;


export namespace gfx
{
  struct SRenderBatch
  {
    SRenderBatch(core::SMeshDrawingInfo inf, int32 first, int32 num)
      : info{inf},
        firstInstance{first},
        numInstances{num}
    {
    }

    core::SMeshDrawingInfo info;
    int32 firstInstance = 0;
    int32 numInstances  = 0;
  };

  
  FVector<SRenderBatch> createRenderBatches(const scene::CScene& scene)
  {
    const auto& renderSystem = scene.systems().renderSystem();
    const auto& batches      = renderSystem.meshBatches();
    
    FVector<SRenderBatch> res;
    res.reserve(batches.size());

    int32 firstInstanceCounter = 0; 
    for (const auto& batch : batches)
    {
      res.emplace_back(batch.drawingInfo(), firstInstanceCounter, batch.instanceIndexes().size());
      firstInstanceCounter += batch.instanceIndexes().size();
    }

    return res;
  }
  

  FVector<core::CInstanceId> allRenderableObjectsInstanceId(const scene::CScene& scene)
  {
    const auto& renderSystem = scene.systems().renderSystem();
    const auto& batches      = renderSystem.meshBatches();

    FVector<core::CInstanceId> res;
    res.reserve(renderSystem.objectsCount());

    int32 currentStartIndex = 0;

    for (const auto& batch : batches)
    {
      const auto& indexes = batch.instanceIndexes();
      memcpy(res.data() + currentStartIndex, indexes.data(), sizeof(sys::CMeshBatch::instances_type) * indexes.size());
      currentStartIndex += indexes.size();
    }

    return res;
  }

  SRenderQueue prepareScene(const scene::CScene& scene)
  {
    SRenderQueue queue{scene.systems().renderSystem().meshBatches()}; // TODO: add culling
    return queue;
  }

  SFrameConstants createFrameConstants(const scene::CScene& scene, core::SWindowDimensions window)
  {
    SFrameConstants res{};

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