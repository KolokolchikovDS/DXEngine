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
    passDesc.addResource(srvRawBufferDesc(ERenderResource::FrameCounts))
            .addResource(uavStructuredBufferDesc(ERenderResource::MeshletCullArgs));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameCounts&)
    {
      const auto& resources = pass.resourceManager();
      cmdList->clearBufferUInt(resources.getBuffer(ERenderResource::MeshletCullArgs), 0);
      
      nvrhi::ComputeState state;
      state.pipeline = pass.computePipeline();
      state.addBindingSet(pass.bindingSet());
      cmdList->setComputeState(state);
      cmdList->dispatch(1, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(passDesc, execFunc));

    const auto fbInfo = resources.pFrameBuffer->getFramebufferInfo();
    if (!m_pipeline)
      createPipeline(fbInfo);

    nvrhi::utils::ClearColorAttachment(cmdList, resources.pFrameBuffer, 0, nvrhi::Color(1.0f));
    nvrhi::utils::ClearDepthStencilAttachment(cmdList, resources.pFrameBuffer, 1, 0);

    auto bindingSetDesc = nvrhi::BindingSetDesc()
                          .addItem(nvrhi::BindingSetItem::ConstantBuffer(0, m_resources->getBuffer(ERenderResource::FrameData)))
                          .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(0, m_resources->getBuffer(ERenderResource::MeshletVertexPositions)))
                          .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(1, m_resources->getBuffer(ERenderResource::MeshletVertexAttributes)))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(2, m_resources->getBuffer(ERenderResource::MeshletTriangles)))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(3, meshletCullPass.visibleMeshletsBuffer()))
                          .addItem(nvrhi::BindingSetItem::StructuredBuffer_SRV(4, m_resources->getBuffer(ERenderResource::InstancesData)))
                          .addItem(nvrhi::BindingSetItem::RawBuffer_SRV(6, instanceCullPass.frameCountsBuffer()));

    nvrhi::BindingSetHandle bindingSet = m_device->createBindingSet(bindingSetDesc, m_bindingLayout);

    nvrhi::MeshletState state;
    state.pipeline       = m_pipeline;
    state.framebuffer    = resources.pFrameBuffer;
    state.indirectParams = meshletCullPass.indirectArgsBuffer();
    state.addBindingSet(bindingSet);
    state.viewport.addViewportAndScissorRect(fbInfo.getViewport());

    cmdList->setMeshletState(state);

    cmdList->dispatchMeshIndirect(0, 1);
  }
}