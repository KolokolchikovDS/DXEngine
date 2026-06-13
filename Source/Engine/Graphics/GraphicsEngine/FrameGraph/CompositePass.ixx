module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.CompositePassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerCompositePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::Composite;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Graphics, "Composite", "Composite"};
    passDesc.addResource(textureSrvDesc(ETextureInstance::ScreenSpaceTextResolveTexture))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      nvrhi::GraphicsState state;
      state.pipeline    = pass.graphicPipeline();
      state.framebuffer = context.pFrameBuffer;
      state.addBindingSet(pass.bindingSet());
      state.viewport.addViewportAndScissorRect(context.pFrameBuffer->getFramebufferInfo().getViewport());
      cmdList->setGraphicsState(state);

      nvrhi::DrawArguments args;
      args.vertexCount = 3;
      cmdList->draw(args);
    };

    nvrhi::RenderState rs{};
    rs.blendState.targets[0].blendEnable    = true;
    rs.blendState.targets[0].srcBlend       = nvrhi::BlendFactor::SrcAlpha;
    rs.blendState.targets[0].destBlend      = nvrhi::BlendFactor::InvSrcAlpha;
    rs.blendState.targets[0].srcBlendAlpha  = nvrhi::BlendFactor::One;
    rs.blendState.targets[0].destBlendAlpha = nvrhi::BlendFactor::One;
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(passDesc, execFunc, std::move(rs)));
  }
}