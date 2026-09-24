module;
#include <nvrhi/nvrhi.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.TonemapPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerTonemapPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::Tonemap;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Graphics, "Tonemap"};
    passDesc.addResource(textureSrvDesc(ETextureInstance::SceneColor))
            .addResource(textureSrvDesc(ETextureInstance::SceneMotionVectors))
            .addResource(textureSrvDesc(ETextureInstance::UpscaledColor))
            .addResource(textureSrvDesc(ETextureInstance::SceneNormals))
            .addResource(textureSrvDesc(ETextureInstance::SsaoHistory))
            .addResource(textureSrvDesc(ETextureInstance::BloomUp))
            .addResource(textureSrvDesc(ETextureInstance::RtDebug))
            .addResource(textureSrvDesc(ETextureInstance::RtDiLighting))
            .addResource(textureSrvDesc(ETextureInstance::RtAODenoised))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(constantBufferDesc(EBufferInstance::FrameData));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      cmdList->setGraphicsState(createGraphicsState(pass, context.pPresentFrameBuffer));

      nvrhi::DrawArguments args;
      args.vertexCount = 3;
      cmdList->draw(args);
    };

    nvrhi::RenderState renderState{};
    renderState.depthStencilState.depthTestEnable  = false;
    renderState.depthStencilState.depthWriteEnable = false;
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}