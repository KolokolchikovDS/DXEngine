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
    passDesc.addResource(constantBufferDesc(ERenderResource::FrameData))
            .addResource(structuredBufferSrvDesc(ERenderResource::InstancesData))
            .addResource(structuredBufferSrvDesc(ERenderResource::MeshletBounds))
            .addResource(structuredBufferSrvDesc(ERenderResource::MeshletCandidates))
            .addResource(rawBufferUavDesc(ERenderResource::FrameCounts))
            .addResource(structuredBufferUavDesc(ERenderResource::VisibleMeshlets));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();
      cmdList->clearBufferUInt(resources.getBuffer(ERenderResource::MeshletDrawArgs), 0);
  
      nvrhi::ComputeState state;
      state.pipeline = pass.computePipeline();
      state.addBindingSet(pass.bindingSet());
      state.indirectParams = resources.getBuffer(ERenderResource::MeshletCullArgs);
      cmdList->setComputeState(state);
      cmdList->dispatchIndirect(0);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(passDesc, execFunc));
  }
}