module;
#include <nvrhi/nvrhi.h>
#include  <Shared/GraphicConfig.h>
module Engine.Graphics.RenderPassRegistry;
import Engine.Graphics.RenderPass;


void gfx::registerInstanceCullPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
{
  constexpr auto renderPassInstance = ERenderPassInstance::InstanceCull;

  CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "InstanceCull"};
  passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
          .addResource(constantBufferDesc(ERenderResource::FrameData))
          .addResource(srvStructuredBufferDesc(ERenderResource::InstancesBatches))
          .addResource(srvStructuredBufferDesc(ERenderResource::InstancesData))
          .addResource(srvStructuredBufferDesc(ERenderResource::MeshletLods))
          .addResource(srvStructuredBufferDesc(ERenderResource::Meshlets))
          .addResource(uavRawBufferDesc(ERenderResource::FrameCounts))
          .addResource(uavStructuredBufferDesc(ERenderResource::MeshletCandidates));

  PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameCounts& frameCounts)
  {
    const auto& resources = pass.resourceManager();
    cmdList->clearBufferUInt(resources.getBuffer(ERenderResource::FrameCounts), 0);

    nvrhi::ComputeState state;
    state.pipeline = pass.computePipeline();
    state.addBindingSet(pass.bindingSet());
    cmdList->setComputeState(state);

    uint32 instanceCount = static_cast<uint32>(frameCounts.instanceCount);
    cmdList->setPushConstants(&instanceCount, sizeof(uint32));
    const uint32 dispatchX = (instanceCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
    cmdList->dispatch(dispatchX, 1, 1);
  };

  frameGraph.addPass(renderPassInstance, builder.buildRenderPass(passDesc, execFunc));
}

void gfx::registerMeshletCullArgsPass(const CRenderPassBuilder&, CFrameGraph&)
{
}


void gfx::registerMeshletCullPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
{
  constexpr auto renderPassInstance = ERenderPassInstance::MeshletCull;

  CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletCull"};
  passDesc.addResource(constantBufferDesc(ERenderResource::FrameData))
          .addResource(srvStructuredBufferDesc(ERenderResource::InstancesData))
          .addResource(srvStructuredBufferDesc(ERenderResource::MeshletBounds))
          .addResource(srvStructuredBufferDesc(ERenderResource::MeshletCandidates))
          .addResource(uavRawBufferDesc(ERenderResource::FrameCounts))
          .addResource(uavStructuredBufferDesc(ERenderResource::VisibleMeshlets));

  PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameCounts&)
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

void gfx::registerMeshletDrawArgsPass(const CRenderPassBuilder&, CFrameGraph&)
{
}

void gfx::registerMeshletDrawPass(const CRenderPassBuilder&, CFrameGraph&)
{
}