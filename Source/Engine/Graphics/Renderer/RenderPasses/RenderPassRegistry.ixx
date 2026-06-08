module;
#include <nvrhi/nvrhi.h>
#include  <Shared/GraphicConfig.h>
export module Engine.Graphics.RenderPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;


export namespace gfx
{
  void registerInstanceCullPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    CRenderPassDesc passDesc{ERenderPassInstance::InstanceCull, ERenderPassType::Compute, "InstanceCull"};
    passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
            .addResource(constantBufferDesc(ERenderResource::FrameData))
            .addResource(srvStructuredBufferDesc(ERenderResource::InstancesBatches))
            .addResource(srvStructuredBufferDesc(ERenderResource::InstancesData))
            .addResource(srvStructuredBufferDesc(ERenderResource::MeshletLods))
            .addResource(srvStructuredBufferDesc(ERenderResource::Meshlets))
            .addResource(uavRawBufferDesc(ERenderResource::FrameCounts))
            .addResource(uavStructuredBufferDesc(ERenderResource::MeshletCandidates));

    frameGraph.addPass(
        builder.buildRenderPass(
            passDesc,
            [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameCounts& frameCounts)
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
            }));
  }

  void registerMeshletCullArgsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    
  }

  void registerMeshletCullPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    CRenderPassDesc passDesc{ERenderPassInstance::MeshletCull, ERenderPassType::Compute, "MeshletCull"};
    passDesc.addResource(constantBufferDesc(ERenderResource::FrameData))
            .addResource(srvStructuredBufferDesc(ERenderResource::InstancesData))
            .addResource(srvStructuredBufferDesc(ERenderResource::MeshletBounds))
            .addResource(srvStructuredBufferDesc(ERenderResource::MeshletCandidates))

            .addResource(uavRawBufferDesc(ERenderResource::FrameCounts))
            .addResource(uavStructuredBufferDesc(ERenderResource::VisibleMeshlets));
  }

  auto bindingSetDesc = nvrhi::BindingSetDesc()
                      .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_resources->getBuffer(ERenderResource::FrameData)))
                      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, m_resources->getBuffer(ERenderResource::InstancesData)))
                      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, m_resources->getBuffer(ERenderResource::MeshletBounds)))
                      .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, cullPass.meshletCandidatesBuffer()))

                      .addItem(nvrhi::BindingSetItem::RawBuffer_UAV(0, cullPass.frameCountsBuffer()))
                      .addItem(nvrhi::BindingSetItem::StructuredBuffer_UAV(1, m_visibleMeshletsBuffer));

  void registerMeshletDrawArgsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    
  }

  void registerMeshletDrawPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    
  }
}