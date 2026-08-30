module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.MeshletCullArgsPassRegistry;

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
  export void registerMeshletCullArgsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullArgs;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletCullArgs"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::MeshletCullArgs));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();
      cmdList->clearBufferUInt(resources.bufferHandle(EBufferInstance::MeshletCullArgs), 0);
      
      nvrhi::ComputeState state;
      state.pipeline = pass.computePipeline();
      state.addBindingSet(pass.bindingSet());
      cmdList->setComputeState(state);
      cmdList->dispatch(1, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}