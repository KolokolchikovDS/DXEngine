module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.ScreenSpaceTextPassRegistry;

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
  export void registerScreenSpaceTextPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::ScreenSpaceText;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "ScreenSpaceText", "ScreenSpaceText"};
    passDesc.addResource(pushConstantsDesc(sizeof(DebugLinesCount)))
            .addResource(constantBufferDesc(ERenderResource::FrameData))
            .addResource(structuredBufferSrvDesc(ERenderResource::DebugLinesRenderQueue));
    
    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
    };

    nvrhi::RenderState rs{};
    rs.depthStencilState.depthTestEnable = false;
    rs.rasterState.cullMode              = nvrhi::RasterCullMode::None;
    
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(passDesc, execFunc, std::move(rs)));
  }
}