module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.GBufferDebugPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;
  }

  // Presentation of the G-buffer: reads the surface inputs the geometry pass stored and writes the
  // view the current G-buffer debug mode asks for into the target the tonemap presents. It runs in
  // those modes only, so a frame that is not looking at the G-buffer pays nothing for it.
  export void registerGBufferDebugPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::GBufferDebug;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "GBufferDebug"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer0))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer2))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureUavDesc(ETextureInstance::RtDebug));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (context.renderMode < RENDER_MODE_GBUFFER_NORMAL || context.renderMode > RENDER_MODE_GBUFFER_MATERIAL)
        return;

      cmdList->setComputeState(createComputeState(pass));

      const auto target = pass.resourceManager().textureHandle(ETextureInstance::RtDebug);
      CHECK(target != nullptr)
      const auto& desc       = target->getDesc();
      const uint32 groupCountX = (desc.width + c_groupSize - 1) / c_groupSize;
      const uint32 groupCountY = (desc.height + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, groupCountY);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
