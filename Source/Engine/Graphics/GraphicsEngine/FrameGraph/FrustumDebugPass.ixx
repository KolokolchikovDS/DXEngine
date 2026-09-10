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
    passDesc.setRendersToScene(true)
            .setPrimitiveType(nvrhi::PrimitiveType::LineList)
            .addResource(constantBufferDesc(EBufferInstance::FrameData));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if ((context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) == 0)
        return;

      cmdList->setGraphicsState(createGraphicsState(pass, context.pFrameBuffer));

      nvrhi::DrawArguments args;
      args.vertexCount = 24;
      cmdList->draw(args);
    };

    // The pass is culling-preview only. After the CullingDepth pass the depth buffer holds the
    // frozen camera's depth, which is not aligned with the render camera the frustum edges are
    // projected through, so the edges must not be depth-tested (they would z-fight or vanish).
    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode               = nvrhi::RasterCullMode::None;
    renderState.depthStencilState.depthTestEnable  = false;
    renderState.depthStencilState.depthWriteEnable = false;
    setAlphaBlendState(renderState);

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}