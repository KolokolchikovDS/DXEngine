export module Engine.Graphics.RenderFrontend;

import Engine.Graphics.Core.Types;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;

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
      res.drawingInfo = data.drawingInfo;
      res.pushConstants.instanceId = static_cast<int>(data.instanceId);
      return res;
    };

    return scene.renderDataView() | std::views::filter(isInitializeAndVisible) | std::views::transform(extractRenderItem)
           | std::ranges::to<FVector<SRenderItem>>();
  }

  SFrameConstants createFrameConstants(const scene::CScene& scene, core::SWindowDimensions window)
  {
    const auto& mainCamera = scene.mainPerspectiveCamera();

    SFrameConstants res{};
    res.view = mainCamera.projMatrix().transpose();

    // TODO: need implement settings
    res.proj = math::createPerspectiveFovLH(
        0.25f * math::c_pi,
        static_cast<float>(window.width) / window.height,
        1.0f,
        1000.0f).transpose();

    res.viewProj = res.proj * res.view;

    return res;
  }
}