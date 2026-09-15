module;
#include <nvrhi/nvrhi.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.SkyBackgroundPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  export void registerSkyBackgroundPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    CRenderPassDesc passDesc{ERenderPassInstance::SkyBackground, ERenderPassType::Graphics, "SkyBackground"};
    passDesc.setRendersToScene(true)
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::EnvironmentRadiance))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      cmdList->setGraphicsState(createGraphicsState(pass, context.pFrameBuffer));

      nvrhi::DrawArguments args;
      args.vertexCount = 3;
      cmdList->draw(args);
    };

    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode                  = nvrhi::RasterCullMode::None;
    // Drawn right after the early opaque pass: the far plane test fills exactly the pixels
    // no geometry touched, so later opaque and transparent draws cover it where they land.
    renderState.depthStencilState.depthTestEnable     = true;
    renderState.depthStencilState.depthFunc           = nvrhi::ComparisonFunc::LessOrEqual;
    renderState.depthStencilState.depthWriteEnable    = false;

    frameGraph.addPass(ERenderPassInstance::SkyBackground,
                       builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}
