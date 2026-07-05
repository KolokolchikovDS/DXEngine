module;
#include <nvrhi/nvrhi.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.DebugDrawPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerDebugDrawPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::DebugDraw;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "DebugDraw", "DebugDraw"};
    passDesc.addResource(pushConstantsDesc(sizeof(DebugLinesCount)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::DebugLinesRenderQueue));
    
    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      nvrhi::MeshletState state;
      state.pipeline    = pass.meshletPipeline();
      state.framebuffer = context.pFrameBuffer;
      state.addBindingSet(pass.bindingSet());
      state.viewport.addViewportAndScissorRect(context.pFrameBuffer->getFramebufferInfo().getViewport());
      cmdList->setMeshletState(state);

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