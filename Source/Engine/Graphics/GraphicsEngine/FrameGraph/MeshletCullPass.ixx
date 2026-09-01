module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.MeshletCullPassRegistry;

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
  export void registerMeshletCullPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCull;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletCull"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletBounds))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletCandidates))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(rawBufferUavDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferUavDesc(EBufferInstance::TransparentVisibleMeshlets));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();
      cmdList->clearBufferUInt(resources.bufferHandle(EBufferInstance::MeshletDrawArgs), 0);
  
      nvrhi::ComputeState state;
      state.pipeline = pass.computePipeline();
      state.addBindingSet(pass.bindingSet());
      state.indirectParams = resources.bufferHandle(EBufferInstance::MeshletCullArgs);
      cmdList->setComputeState(state);
      cmdList->dispatchIndirect(0);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}