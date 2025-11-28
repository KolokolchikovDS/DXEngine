export module Engine.Graphics.RenderFrontend;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

import <ranges>;


namespace gfx
{
  FVector<core::SRenderItem> prepareScene(const scene::CScene& scene)
  {
    auto isInitializeAndVisible = [](const core::SMeshRenderData& data) { return data.isInitialize && data.isVisible; };
    auto res = scene.renderDataView()
                          | std::views::filter(isInitializeAndVisible)
                          | std::ranges::to<FVector<core::SRenderItem>>();
    return res;
  }
}