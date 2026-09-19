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
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereSkyView))
            .addResource(textureSrvDesc(ETextureInstance::CloudsColor))
            .addResource(textureSrvDesc(ETextureInstance::CloudShadowMap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp));

    // The sky is physical now: no asset is sampled, the tables the atmosphere passes built hold
    // every scattering order and the sun disk is composited on top of the lookup.
    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      auto state = createGraphicsState(pass, context.pFrameBuffer);
      cmdList->setGraphicsState(state);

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
