module;
#include <nvrhi/nvrhi.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.DebugDrawPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerDebugDrawPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::DebugDraw;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "DebugDraw"};
    passDesc.setRendersToScene(true)
            .addResource(pushConstantsDesc(sizeof(DebugLinesCount)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::DebugLinesRenderQueue));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      cmdList->setMeshletState(createMeshletState(pass, context.pFrameBuffer, pass.meshletPipeline()));

      DebugLinesCount lines;
      lines.value = static_cast<uint32>(context.counts.debugLinesCount);
      cmdList->setPushConstants(&lines, sizeof(DebugLinesCount));

      const auto dispatchXSize = static_cast<uint32>(context.counts.debugLinesCount) / 64 + 1;
      cmdList->dispatchMesh(dispatchXSize, 1, 1);
    };

    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode = nvrhi::RasterCullMode::None;

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}