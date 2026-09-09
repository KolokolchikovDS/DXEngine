module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.CompositePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerCompositePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::Composite;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Graphics, "Composite"};
    passDesc.addResource(textureSrvDesc(ETextureInstance::ScreenSpaceTextResolveTexture))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbCurr))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbPrev));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      cmdList->setGraphicsState(createGraphicsState(pass, context.pPresentFrameBuffer));

      nvrhi::DrawArguments args;
      args.vertexCount = 3;
      cmdList->draw(args);
    };

    nvrhi::RenderState renderState{};
    // The display framebuffer's depth is never written by any pass, so the fullscreen
    // blend must not depth-test against its uninitialized contents.
    renderState.depthStencilState.depthTestEnable  = false;
    renderState.depthStencilState.depthWriteEnable = false;
    setAlphaBlendState(renderState);
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}