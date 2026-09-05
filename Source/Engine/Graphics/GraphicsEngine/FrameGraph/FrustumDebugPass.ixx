module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.FrustumDebugPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerFrustumDebugPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::FrustumDebug;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Graphics, "FrustumDebug"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if ((context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) == 0)
        return;

      cmdList->setGraphicsState(createGraphicsState(pass, context.pFrameBuffer));

      nvrhi::DrawArguments args;
      args.vertexCount = 36;
      cmdList->draw(args);
    };

    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode               = nvrhi::RasterCullMode::None;
    renderState.depthStencilState.depthWriteEnable = false;
    setAlphaBlendState(renderState);

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}