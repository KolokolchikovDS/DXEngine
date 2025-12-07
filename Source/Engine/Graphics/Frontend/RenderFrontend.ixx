export module Engine.Graphics.RenderFrontend;

import Engine.Graphics.Core.Types;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

import <ranges>;


namespace gfx
{
  export FVector<core::SMeshDrawingInfo> prepareScene(const scene::CScene& scene)
  {
    // TODO: Culling, Bathing etc

    auto isInitializeAndVisible = [](const core::SMeshRenderData& data) { return data.isInitialize && data.isVisible; };
    auto extractRenderItem      = [](const core::SMeshRenderData& data) { return data.drawingInfo; };

    return scene.renderDataView() | std::views::filter(isInitializeAndVisible) | std::views::transform(extractRenderItem)
           | std::ranges::to<FVector<core::SMeshDrawingInfo>>();
  }

  SFrameConstants createFrameConstants(const scene::CScene& scene)
  {
    
  }
  
}