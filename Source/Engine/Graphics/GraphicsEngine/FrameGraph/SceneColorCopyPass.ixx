module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
#include <algorithm>
export module Engine.Graphics.SceneColorCopyPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;
  }

  // Snapshot of the opaque frame, taken between the late opaque draws and the transparent list: the
  // transmissive materials read what is behind them from here (they cannot sample the scene color they
  // are drawn into). One dispatch per 8x8 tile, no sampler involved.
  export void registerSceneColorCopyPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    CRenderPassDesc passDesc{ERenderPassInstance::SceneColorCopy, ERenderPassType::Compute, "SceneColorCopy"};
    passDesc.addResource(textureSrvDesc(ETextureInstance::SceneColor))
            .addResource(textureUavDesc(ETextureInstance::SceneColorCopy));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto texture = pass.resourceManager().textureHandle(ETextureInstance::SceneColorCopy);
      CHECK(texture != nullptr)
      const auto& desc = texture->getDesc();

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      cmdList->dispatch((desc.width + c_groupSize - 1) / c_groupSize, (desc.height + c_groupSize - 1) / c_groupSize);
    };

    frameGraph.addPass(ERenderPassInstance::SceneColorCopy, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
