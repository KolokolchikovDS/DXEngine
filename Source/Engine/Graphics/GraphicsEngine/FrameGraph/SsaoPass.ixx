module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.SsaoPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  export void registerSsaoPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::Ssao;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "Ssao"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureSrvDesc(ETextureInstance::SceneNormals))
            .addResource(textureUavDesc(ETextureInstance::SsaoHistory));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // SSAO feeds the lit draws; debug-only views neither need nor afford it.
      // The history goes stale while disabled and heals in one frame.
      if (!context.ssaoEnabled)
        return;
      if (context.renderMode != RENDER_MODE_LIT && context.renderMode != RENDER_MODE_NIGHT)
        return;

      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      const uint32 width  = static_cast<uint32>(fbInfo.width);
      const uint32 height = static_cast<uint32>(fbInfo.height);
      cmdList->dispatch((width + 7) / 8, (height + 7) / 8, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
