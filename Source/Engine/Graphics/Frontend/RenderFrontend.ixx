export module Engine.Graphics.RenderFrontend;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

import <ranges>;


namespace gfx
{
  export FVector<core::SRenderItem> prepareScene(const scene::CScene& scene)
  {
    // TODO: Culling, Bathing etc

    auto isInitializeAndVisible = [](const core::SMeshRenderData& data) { return data.isInitialize && data.isVisible; };
    auto extractRenderItem      = [](const core::SMeshRenderData& data) { return data.renderItem; };

    auto res = scene.renderDataView() | std::views::filter(isInitializeAndVisible) | std::views::transform(extractRenderItem)
               | std::ranges::to<FVector<core::SRenderItem>>();
    return res;
  }
}