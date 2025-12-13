export module Engine.Graphics.RenderFrontend;

import Engine.Graphics.Core.Types;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;

import <ranges>;


export namespace gfx
{
  FVector<SRenderItem> prepareScene(const scene::CScene& scene)
  {
    // TODO: Culling, Bathing etc

    auto isInitializeAndVisible = [](const core::SMeshRenderData& data) { return data.isInitialize && data.isVisible; };
    auto extractRenderItem      = [](const core::SMeshRenderData& data)
    {
      SRenderItem res{};
      res.drawingInfo              = data.drawingInfo;
      res.pushConstants.instanceId = static_cast<int>(data.instanceId);
      return res;
    };

    return scene.renderDataView() | std::views::filter(isInitializeAndVisible) | std::views::transform(extractRenderItem)
           | std::ranges::to<FVector<SRenderItem>>();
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