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
    auto extractRenderItem      = [](const core::SMeshRenderData& data) { return SRenderItem{.drawingInfo = data.drawingInfo, .pushConstants.instanceId = 0 }; }; // TODO: need to take right InstanceID

    return scene.renderDataView() | std::views::filter(isInitializeAndVisible) | std::views::transform(extractRenderItem)
           | std::ranges::to<FVector<SRenderItem>>();
  }

  SFrameConstants createFrameConstants(const scene::CScene& scene, core::SWindowDimensions window)
  {
    const auto& mainCamera = scene.mainPerspectiveCamera();

    SFrameConstants res{};
    res.view = mainCamera.projMatrix().transpose();
    res.proj = math::createPerspectiveFovLH(0.25f * math::c_pi, static_cast<float>(window.width) / window.height, 1.0f, 1000.0f).
        // TODO: need implement settings
        transpose();
    
    res.viewProj = res.proj * res.view;

    return res;
  }
}